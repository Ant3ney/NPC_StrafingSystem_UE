//#!/usr/bin/env node
/**
 * Generate a clang++ response (.rsp) file that includes:
 *   -I <dir>   for every directory that contains at least one header
 *   ...plus all parent directories up to the scanned root.
 *
 * NOTES:
 * - No -include lines are emitted (per request).
 * - Duplicates are deduped.
 */

const fs = require('fs');
const fsp = require('fs/promises');
const path = require('path');

// ---------- CLI parsing ----------
const args = process.argv.slice(2);
if (args.length === 0) {
  console.error('Usage: node make-ue5-rsp.js <root1> [<root2> ...] --out <file> [--exts=.h,.hpp,.inl] [--posix|--win] [--dry]');
  process.exit(1);
}

function getFlag(name, fallback = undefined) {
  const i = args.findIndex(a => a === name || a.startsWith(name + '='));
  if (i === -1) return fallback;
  const val = args[i].includes('=') ? args[i].split('=').slice(1).join('=') : args[i + 1];
  if (!val || val.startsWith('--')) return fallback;
  return val;
}
function hasFlag(name) {
  return args.includes(name);
}

// Positional roots (everything until first `--...`)
const firstOpt = args.findIndex(a => a.startsWith('--'));
const roots = (firstOpt === -1 ? args : args.slice(0, firstOpt)).map(r => path.resolve(r));
if (roots.length === 0) {
  console.error('Error: You must provide at least one root path to scan.');
  process.exit(1);
}
const outFile = getFlag('--out', 'ue5_all_includes.rsp');
const extsCsv = getFlag('--exts', '.h,.hpp,.inl');
const forceWin = hasFlag('--win');
const forcePosix = hasFlag('--posix') || !forceWin; // default to posix (forward slashes)
const dryRun = hasFlag('--dry');

// ---------- Config ----------
const HEADER_EXTS = new Set(
  extsCsv.split(',').map(s => s.trim().toLowerCase()).filter(Boolean)
);

// Directories to skip anywhere in the path (by name match)
const SKIP_DIR_BASENAMES = new Set([
  '.git', '.hg', '.svn', '.vs', '.idea', 'node_modules', '__pycache__',
  'Binaries', 'DerivedDataCache', 'Intermediate', 'Saved', 'Content',
  'Documentation', 'Extras', 'FeaturePacks', 'Samples', 'Templates'
]);

// Fast substring patterns to skip large irrelevant subtrees by path fragment:
const SKIP_PATH_FRAGMENTS = [
  `${path.sep}Binaries${path.sep}`,
  `${path.sep}Intermediate${path.sep}`,
  `${path.sep}DerivedDataCache${path.sep}`,
  `${path.sep}Saved${path.sep}`,
  `${path.sep}Content${path.sep}`,
  `${path.sep}.git${path.sep}`,
  `${path.sep}.vs${path.sep}`,
  `${path.sep}.idea${path.sep}`,
  `${path.sep}node_modules${path.sep}`
];

// ---------- Helpers ----------
const SEP = forcePosix ? '/' : path.sep;
function toStyle(p) {
  return forcePosix ? p.replace(/\\/g, '/') : p;
}

function norm(p) {
  const resolved = path.resolve(p);
  return toStyle(resolved);
}

function shouldSkipDir(dirFullPath) {
  const base = path.basename(dirFullPath);
  if (SKIP_DIR_BASENAMES.has(base)) return true;

  const check = dirFullPath + path.sep; // ensure trailing sep for contains checks
  for (const frag of SKIP_PATH_FRAGMENTS) {
    if (check.includes(frag)) return true;
  }
  return false;
}

async function* walk(dir) {
  let entries;
  try {
    entries = await fsp.readdir(dir, { withFileTypes: true });
  } catch (e) {
    return;
  }
  for (const ent of entries) {
    const full = path.join(dir, ent.name);
    if (ent.isDirectory()) {
      if (!shouldSkipDir(full)) {
        yield* walk(full);
      }
    } else if (ent.isFile()) {
      yield full;
    }
  }
}

function isHeader(file) {
  const ext = path.extname(file).toLowerCase();
  return HEADER_EXTS.has(ext);
}

function q(p) {
  return `"${p}"`;
}

// Longest matching root that contains p
function findEnclosingRoot(p, rootsNorm) {
  let best = null;
  for (const r of rootsNorm) {
    if (p === r || p.startsWith(r + SEP)) {
      if (!best || r.length > best.length) best = r;
    }
  }
  return best;
}

// Yield dir and all parents up to (and including) rootBound
function* ancestorsWithin(dir, rootBound) {
  const seen = new Set();
  let current = dir.endsWith(SEP) ? dir.slice(0, -1) : dir;
  const rootClean = rootBound.endsWith(SEP) ? rootBound.slice(0, -1) : rootBound;

  while (true) {
    if (seen.has(current)) break;
    seen.add(current);
    yield current;

    if (current === rootClean) break;

    let next = toStyle(path.dirname(current));
    if (next === current) break;        // safety
    if (!next || next.length < rootClean.length) break;
    if (!next.startsWith(rootClean)) break;

    current = next;
  }
}

// ---------- Main ----------
(async function main() {
  const includeDirs = new Set();      // leaf include dirs (with headers)
  const expandedDirs = new Set();     // leaf + all parents
  const rootsNorm = roots.map(r => norm(r));

  const t0 = Date.now();
  let filesSeen = 0;

  for (const root of roots) {
    console.log(`[scan] ${root}`);
    for await (const file of walk(root)) {
      filesSeen++;
      if (isHeader(file)) {
        const fileN = norm(file);
        const dirN = norm(path.dirname(file));
        includeDirs.add(dirN);
      }
    }
  }

  // Expand each include dir up to its root
  for (const d of includeDirs) {
    const root = findEnclosingRoot(d, rootsNorm);
    if (root) {
      for (const anc of ancestorsWithin(d, root)) {
        expandedDirs.add(anc);
      }
    } else {
      // Fallback: if no root matched (shouldn't happen), just add the dir itself
      expandedDirs.add(d);
    }
  }

  // Final sorted list
  const dirList = Array.from(expandedDirs).sort();

  console.log(`[done] scanned files: ${filesSeen.toLocaleString()}`);
  console.log(`[done] leaf header dirs: ${includeDirs.size.toLocaleString()}`);
  console.log(`[done] total -I dirs (expanded): ${dirList.length.toLocaleString()}`);

  if (dryRun) {
    console.log('[dry] Not writing .rsp (use --out <file> to write)');
    return;
  }

  await new Promise((resolve, reject) => {
    const out = fs.createWriteStream(outFile, { encoding: 'utf8' });
    out.on('error', reject);
    out.on('finish', resolve);

    for (const d of dirList) {
      out.write(`-I ${q(d)}\n`);
    }
    out.end();
  });

  const ms = (Date.now() - t0).toLocaleString();
  console.log(`[write] ${outFile}`);
  console.log(`[time] ${ms} ms`);
})().catch(err => {
  console.error('Error:', err && err.stack || err);
  process.exit(1);
});
