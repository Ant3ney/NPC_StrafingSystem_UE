//#!/usr/bin/env node
/**
 * Merge two compile_commands.json files.
 * - For the same "file", merge/union the "arguments" arrays.
 * - Supports entries that use "command" (string) by splitting safely into tokens.
 * - Writes only "arguments" in output (no "command").
 * - Preserves the preferred entry's "directory" (default prefers first JSON).
 *
 * Deduping:
 * - Exact token dedupe
 * - Flag/value pairs dedupe for: -I, -isystem, -include, -imacros, -D, -U, -Xclang, -x
 * - Also supports combined forms like "-IC:/path"
 */

const fs = require('fs');
const path = require('path');

const args = process.argv.slice(2);
if (args.length < 2) {
  console.error('Usage: node merge-compile-commands.js <A.json> <B.json> --out <merged.json> [--prefer 1|2] [--win] [--no-dedupe]');
  process.exit(1);
}
function getFlag(name, fallback) {
  const i = args.findIndex(a => a === name || a.startsWith(name + '='));
  if (i === -1) return fallback;
  if (args[i].includes('=')) return args[i].split('=').slice(1).join('=');
  const v = args[i + 1];
  return (!v || v.startsWith('--')) ? fallback : v;
}
function hasFlag(name) { return args.includes(name); }

const inA = path.resolve(args[0]);
const inB = path.resolve(args[1]);
const outPath = path.resolve(getFlag('--out', 'merged.compile_commands.json'));
const prefer = parseInt(getFlag('--prefer', '1'), 10) === 2 ? 2 : 1;
const keepWin = hasFlag('--win');
const doDedupe = !hasFlag('--no-dedupe');

// ---- Helpers ----
function toStyle(p) { return keepWin ? p.replace(/\//g, '\\') : p.replace(/\\/g, '/'); }
const IS_WIN = process.platform === 'win32' || keepWin;
function normFileKey(p) {
  // Key used for merging: normalize slashes, absolute, optionally lowercase on Windows
  let s = toStyle(path.resolve(p));
  if (IS_WIN) s = s.toLowerCase();
  return s;
}

// Split a shell command string into argv tokens (basic quote/escape handling)
function splitCmd(cmd) {
  const out = [];
  let i = 0, cur = '', inSingle = false, inDouble = false;
  while (i < cmd.length) {
    const ch = cmd[i++];
    if (inSingle) {
      if (ch === "'") inSingle = false; else cur += ch;
    } else if (inDouble) {
      if (ch === '"') inDouble = false;
      else if (ch === '\\') { if (i < cmd.length) cur += cmd[i++]; }
      else cur += ch;
    } else {
      if (ch === "'") inSingle = true;
      else if (ch === '"') inDouble = true;
      else if (/\s/.test(ch)) { if (cur) { out.push(cur); cur = ''; } }
      else if (ch === '\\') { if (i < cmd.length) cur += cmd[i++]; }
      else cur += ch;
    }
  }
  if (cur) out.push(cur);
  return out;
}

function asArgumentsArray(entry) {
  if (Array.isArray(entry.arguments)) return entry.arguments.slice();
  if (typeof entry.command === 'string') return splitCmd(entry.command);
  return [];
}

// Build a dedupe key for a token (and maybe its value)
const PAIR_FLAGS = new Set(['-I','-isystem','-include','-imacros','-D','-U','-Xclang','-x']);
function combinedFlagKey(tok) {
  // handle combined forms like -I<path>
  if (tok.startsWith('-I') && tok.length > 2) return ['-I', tok.slice(2)];
  return null;
}
function makeKeyList(argv) {
  // produce list of [spanLen, key] pairs for deduping
  const keys = [];
  for (let i = 0; i < argv.length; i++) {
    const t = argv[i];
    // Combined -I<path>
    const comb = combinedFlagKey(t);
    if (comb) { keys.push([1, `PAIR\0-I\0${comb[1]}`]); continue; }

    if (PAIR_FLAGS.has(t) && i + 1 < argv.length) {
      keys.push([2, `PAIR\0${t}\0${argv[i+1]}`]);
      i++; // skip value
      continue;
    }
    keys.push([1, `TOK\0${t}`]);
  }
  return keys;
}

function unionArgs(base, add) {
  if (!doDedupe) return base.concat(add);

  const out = base.slice();
  const baseKeys = new Set(makeKeyList(base).map(k => k[1]));

  // try to avoid duplicating the final "source file" token:
  const baseLast = base.length ? base[base.length - 1] : null;
  const addLast  = add.length ? add[add.length - 1] : null;

  for (let i = 0; i < add.length; ) {
    // If this is the *final* token in add and looks like the source file,
    // skip it if base already ends with the same token.
    if (i === add.length - 1 && baseLast && addLast && addLast === baseLast) {
      // skip the last (source file) token
      break;
    }

    const t = add[i];
    const comb = combinedFlagKey(t);
    if (comb) {
      const k = `PAIR\0-I\0${comb[1]}`;
      if (!baseKeys.has(k)) {
        out.push(t);
        baseKeys.add(k);
      }
      i += 1;
      continue;
    }

    if (PAIR_FLAGS.has(t) && i + 1 < add.length) {
      const v = add[i+1];
      const k = `PAIR\0${t}\0${v}`;
      if (!baseKeys.has(k)) {
        out.push(t, v);
        baseKeys.add(k);
      }
      i += 2;
      continue;
    }

    const k = `TOK\0${t}`;
    if (!baseKeys.has(k)) {
      out.push(t);
      baseKeys.add(k);
    }
    i += 1;
  }

  // Ensure we end with the preferred source file token:
  if (baseLast && (!out.length || out[out.length - 1] !== baseLast)) out.push(baseLast);
  return out;
}

function normalizeEntry(e) {
  const fileAbs = toStyle(path.resolve(e.file));
  const dirAbs  = toStyle(path.resolve(e.directory || path.dirname(fileAbs)));
  const argv    = asArgumentsArray(e);
  return { file: fileAbs, directory: dirAbs, arguments: argv };
}

function readJsonArray(p) {
  const text = fs.readFileSync(p, 'utf8');
  const data = JSON.parse(text);
  if (!Array.isArray(data)) throw new Error(`Not an array: ${p}`);
  return data;
}

// ---- Merge ----
const A = readJsonArray(inA).map(normalizeEntry);
const B = readJsonArray(inB).map(normalizeEntry);

const map = new Map(); // key=file path (normalized for OS)
const idx = new Map(); // remember which input an entry came from (1 or 2), for prefer fallback

for (const e of (prefer === 1 ? A : B)) {
  const k = normFileKey(e.file);
  map.set(k, e);
  idx.set(k, prefer);
}
for (const e of (prefer === 1 ? B : A)) {
  const k = normFileKey(e.file);
  if (!map.has(k)) {
    map.set(k, e);
    idx.set(k, prefer === 1 ? 2 : 1);
    continue;
  }
  // Merge with existing
  const existing = map.get(k);
  const base = (idx.get(k) === prefer) ? existing : e;
  const add  = (idx.get(k) === prefer) ? e : existing;

  const mergedArgs = unionArgs(base.arguments, add.arguments);
  const merged = {
    file: existing.file, // same file
    directory: base.directory, // prefer selected
    arguments: mergedArgs
  };
  map.set(k, merged);
  idx.set(k, prefer); // merged now follows preferred basis
}

// Sorted output for stability
const out = Array.from(map.values()).sort((a, b) => a.file.localeCompare(b.file));

// Ensure output paths style matches desired slashes
for (const e of out) {
  e.file = toStyle(e.file);
  e.directory = toStyle(e.directory);
}

fs.writeFileSync(outPath, JSON.stringify(out, null, 2), 'utf8');
console.log(`[merge] ${inA}`);
console.log(`[merge] ${inB}`);
console.log(`[out]   ${outPath}`);
console.log(`[count] ${out.length} entries`);

