
//#!/usr/bin/env node
/**
 * Generate compile_commands.json for a UE5 project so clangd/LSP can index it.
 *
 * Includes:
 *  - .cpp            -> ["clang++.exe", "@<rsp>", "<rel>"]
 *  - .h              -> ["clang++.exe", "-x", "c++", "@<rsp>", "<rel>"]
 *  - .generated.h    -> ["clang++.exe", "-x", "c++-header", "@<rsp>", "<rel>"]
 *
 * Scans the entire project root, skipping junk (Binaries/DerivedDataCache/Saved/Content/.git/etc).
 * Also pulls UHT-generated headers from Intermediate (any *.generated.h).
 */

const fs = require('fs');
const fsp = require('fs/promises');
const path = require('path');

const args = process.argv.slice(2);
if (!args.length) {
  console.error('Usage: node make-compile-commands.js <project_root> [--rsp <path>] [--out <file>] [--clang <exe>] [--win] [--dry]');
  process.exit(1);
}

function getFlag(name, fallback) {
  const i = args.findIndex(a => a === name || a.startsWith(name + '='));
  if (i === -1) return fallback;
  if (args[i].includes('=')) {
    return args[i].split('=').slice(1).join('=');
  }
  const v = args[i + 1];
  return (!v || v.startsWith('--')) ? fallback : v;
}
function hasFlag(name) { return args.includes(name); }

// positional: project root
const firstOpt = args.findIndex(a => a.startsWith('--'));
const projectRoot = path.resolve((firstOpt === -1 ? args : args.slice(0, firstOpt))[0]);

const rspPath = getFlag('--rsp', path.join(projectRoot, 'clangd_min.rsp'));
const outPath = getFlag('--out', path.join(projectRoot, 'compile_commands.json'));
const clangExe = getFlag('--clang', 'clang++.exe');
const keepWin = hasFlag('--win');
const dryRun = hasFlag('--dry');

const SKIP_DIR_BASENAMES = new Set([
  '.git', '.hg', '.svn', '.vs', '.idea', 'node_modules', '__pycache__',
  'Binaries', 'DerivedDataCache', 'Saved', 'Content'
]);

const SEP = keepWin ? '\\' : '/';
function toStyle(p) { return keepWin ? p.replace(/\//g, '\\') : p.replace(/\\/g, '/'); }
function normAbs(p) { return toStyle(path.resolve(p)); }
function relFromRoot(absPath) { return toStyle(path.relative(projectRoot, absPath)); }

async function* walk(dir) {
  let entries;
  try {
    entries = await fsp.readdir(dir, { withFileTypes: true });
  } catch {
    return;
  }
  for (const ent of entries) {
    const full = path.join(dir, ent.name);
    if (ent.isDirectory()) {
      const base = ent.name;
      if (SKIP_DIR_BASENAMES.has(base)) continue; // skip junk
      // Allow Intermediate because we need UHT headers, but we’ll filter by extension later
      yield* walk(full);
    } else if (ent.isFile()) {
      yield full;
    }
  }
}

// Filters
function isCpp(p) { return p.toLowerCase().endsWith('.cpp'); }
function isH(p) { return p.toLowerCase().endsWith('.h') && !p.toLowerCase().endsWith('.generated.h'); }
function isGeneratedH(p) { return p.toLowerCase().endsWith('.generated.h'); }

// Build one entry matching your example shape
function makeEntry(fileAbs, rel, kind /* 'cpp'|'h'|'generated-h' */) {
  const entry = {
    file: normAbs(fileAbs),
    directory: normAbs(projectRoot),
    arguments: []
  };

  if (kind === 'cpp') {
    entry.arguments = [
      clangExe,
      '@' + toStyle(rspPath),
      rel
    ];
  } else if (kind === 'h') {
    entry.arguments = [
      clangExe,
      '-x', 'c++',
      '@' + toStyle(rspPath),
      rel
    ];
  } else if (kind === 'generated-h') {
    entry.arguments = [
      clangExe,
      '-x', 'c++-header',
      '@' + toStyle(rspPath),
      rel
    ];
  }

  return entry;
}

(async function main() {
  console.log(`[scan] ${projectRoot}`);
  const entries = [];
  const seen = new Set(); // dedupe by absolute file path

  let scanned = 0, kept = 0;
  for await (const abs of walk(projectRoot)) {
    scanned++;

    const rel = relFromRoot(abs);
    const relStyled = rel; // already styled
    const absStyled = normAbs(abs);

    // Decide inclusion based on extension/type
    let kind = null;
    if (isCpp(abs)) kind = 'cpp';
    else if (isGeneratedH(abs)) kind = 'generated-h';
    else if (isH(abs)) kind = 'h';

    if (!kind) continue;

    // Optionally, keep project-root scoped only:
    // (We already walk inside projectRoot only.)

    if (seen.has(absStyled)) continue;
    seen.add(absStyled);

    entries.push(makeEntry(absStyled, relStyled, kind));
    kept++;
  }

  // Sort by file path for stability
  entries.sort((a, b) => a.file.localeCompare(b.file));

  console.log(`[done] scanned files: ${scanned.toLocaleString()}`);
  console.log(`[done] compile_commands entries: ${kept.toLocaleString()}`);
  if (dryRun) {
    console.log('[dry] Not writing file. Use --out <file> to write.');
    return;
  }

  await fsp.writeFile(outPath, JSON.stringify(entries, null, 2), 'utf8');
  console.log(`[write] ${outPath}`);
})().catch(err => {
  console.error('Error:', err && err.stack || err);
  process.exit(1);
});
