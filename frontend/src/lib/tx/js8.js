// JS8 transmit (rig station): message -> frames -> 75-bit payloads -> tones
// -> CPFSK audio.
//
// The frame packer is the exact inverse of modules/js8.js decodeFrame() (a
// port of JS8Call's varicode.cpp), and is checked against it: every frame
// built here must decode back to what went in. The bits -> tones step is
// JS8Call's genjs8() in the wasm (js8_encode_payload). Audio is plain CPFSK,
// as JS8Call's Modulator sends it (no Gaussian shaping, unlike FT8).
//
// Supported: heartbeat (HB) and CQ (heartbeat frame, alt bit), directed
// commands without checksums (SNR, 73, RR, ACK, AGN?, ...), and directed free
// text ("DXCALL text": directed frame + Huffman data frames). Messages that
// JS8Call checksums (MSG, QUERY, ...) are not offered.

import {
  ALPHANUMERIC, NBASECALL, NBASEGRID, I3_FIRST, I3_LAST,
  FRAME_HEARTBEAT, FRAME_DIRECTED, BASECALLS, DIRECTED_CMDS, SNR_CMDS, HUFF_DECODE,
} from "../../modules/js8-tables.js";
import { unpackGrid } from "../../modules/js8.js";

// ── Submodes (kJS8_submodes) ──────────────────────────────────────────────
export const JS8_SUBMODES = [
  { key: 0, name: "Normal", nsps: 1920, period: 15, startDelay: 0.5 },
  { key: 1, name: "Fast", nsps: 1200, period: 10, startDelay: 0.2 },
  { key: 2, name: "Turbo", nsps: 600, period: 6, startDelay: 0.1 },
  { key: 3, name: "Slow", nsps: 3840, period: 30, startDelay: 0.5 },
  { key: 4, name: "Ultra", nsps: 384, period: 4, startDelay: 0.1 },
];

// ── Packing helpers ───────────────────────────────────────────────────────
function putInt(bits, value, len) {
  for (let i = len - 1; i >= 0; i--) bits.push(Number((BigInt(value) >> BigInt(i)) & 1n));
}

const CALL_OF = new Map([...BASECALLS].map(([v, name]) => [name, v]));

/** 28-bit base callsign (inverse of unpackCallsign), or the group value. */
export function packCallsign(callIn) {
  let call = String(callIn).toUpperCase().trim();
  if (CALL_OF.has(call)) return CALL_OF.get(call);
  // The upstream workarounds, applied the way unpackCallsign undoes them.
  if (call.startsWith("3DA0")) call = "3D0" + call.slice(4);
  if (call.startsWith("3X") && /[A-Z]/.test(call[2] || "")) call = "Q" + call.slice(2);
  if (call.length < 6 && !/[0-9]/.test(call[2] || "")) call = " " + call;
  call = call.padEnd(6, " ");
  if (call.length !== 6 || !/[0-9]/.test(call[2])) return null;
  const ix = (c) => ALPHANUMERIC.indexOf(c);
  if ([...call].some((c) => ix(c) < 0)) return null;
  let v = ix(call[0]);
  v = v * 36 + ix(call[1]);
  v = v * 10 + ix(call[2]);
  for (let i = 3; i < 6; i++) {
    const k = ix(call[i]) - 10;
    if (k < 0 || k > 26) return null;
    v = v * 27 + k;
  }
  return v < NBASECALL ? v : null;
}

/** 50-bit compound callsign (inverse of unpackAlphaNumeric50). */
export function packAlphaNumeric50(value) {
  let w = String(value).toUpperCase().replace(/[^A-Z0-9/@]/g, "");
  if (w.length < 3) w = w.padEnd(3, " ");
  if (w.length > 3 && w[3] !== "/") w = w.slice(0, 3) + " " + w.slice(3);
  if (w.length < 7) w = w.padEnd(7, " ");
  if (w.length > 7 && w[7] !== "/") w = w.slice(0, 7) + " " + w.slice(7);
  w = w.padEnd(11, " ").slice(0, 11);
  const ix = (c) => { const i = ALPHANUMERIC.indexOf(c); return i < 0 ? 36 : i; };
  let v = BigInt(ix(w[0]));
  for (const i of [1, 2]) v = v * 38n + BigInt(ix(w[i]));
  v = v * 2n + (w[3] === "/" ? 1n : 0n);
  for (const i of [4, 5, 6]) v = v * 38n + BigInt(ix(w[i]));
  v = v * 2n + (w[7] === "/" ? 1n : 0n);
  for (const i of [8, 9, 10]) v = v * 38n + BigInt(ix(w[i]));
  return v;
}

// Grid: the exact inverse of unpackGrid, built from it once.
let GRID_OF = null;
export function packGrid(grid) {
  if (!GRID_OF) {
    GRID_OF = new Map();
    for (let v = 0; v <= NBASEGRID; v++) { const g = unpackGrid(v); if (g && !GRID_OF.has(g)) GRID_OF.set(g, v); }
  }
  const g = String(grid || "").toUpperCase().slice(0, 4);
  return GRID_OF.has(g) ? GRID_OF.get(g) : null;
}

const HUFF_OF = new Map([...HUFF_DECODE].map(([code, ch]) => [ch, code]));
function huffCodes(text) {
  const out = [];
  for (const ch of String(text).toUpperCase()) {
    const c = HUFF_OF.get(ch);
    if (c !== undefined) out.push(c);
  }
  return out;
}

const CMD_OF = new Map([...DIRECTED_CMDS].map(([v, raw]) => [raw.trim(), v]));
/** Directed commands that need no checksum, as typed after the callsign. */
export const JS8_SIMPLE_CMDS = ["SNR", "SNR?", "73", "RR", "ACK", "NACK", "AGN?", "GRID?", "INFO?", "STATUS?", "HEARING?", "QSL?", "QSL", "FB", "SK", "YES", "NO", "HW CPY?", "DIT DIT"];

// ── Frames (72 bits each) ─────────────────────────────────────────────────
function heartbeatFrame(call, grid, alt) {
  const bits = [];
  putInt(bits, FRAME_HEARTBEAT, 3);
  putInt(bits, packAlphaNumeric50(call), 50);
  const g = packGrid(grid);
  const num = ((g === null ? NBASEGRID + 1 : g) & 0x7fff) | (alt ? 0x8000 : 0);
  putInt(bits, num >> 5, 11);
  putInt(bits, ((num & 31) << 3), 8);
  return bits;
}

function directedFrame(from, to, cmd, extra = 0) {
  const pf = /\/P$/.test(from), pt = /\/P$/.test(to);
  const f = packCallsign(from.replace(/\/P$/, "")), t = packCallsign(to.replace(/\/P$/, ""));
  if (f === null || t === null) return null;
  const bits = [];
  putInt(bits, FRAME_DIRECTED, 3);
  putInt(bits, f, 28);
  putInt(bits, t, 28);
  putInt(bits, cmd & 31, 5);
  putInt(bits, (pf ? 128 : 0) | (pt ? 64 : 0) | (extra & 63), 8);
  return bits;
}

/** Plain (Huffman) data frames: [1][0][code bits][0][1 ... 1], whole characters only. */
function dataFrames(text) {
  const codes = huffCodes(text);
  const frames = [];
  let cur = [];
  let used = 0;
  const flush = () => {
    const bits = [1, 0];
    for (const c of cur) for (const b of c) bits.push(b === "1" ? 1 : 0);
    bits.push(0);
    while (bits.length < 72) bits.push(1);
    frames.push(bits);
    cur = []; used = 0;
  };
  for (const c of codes) {
    if (used + c.length > 69) flush();
    cur.push(c); used += c.length;
  }
  if (cur.length) flush();
  return frames;
}

/**
 * A message as frames, each { bits: 72, i3bit }.
 * kind: 'hb' | 'cq' | 'directed'  (directed: to + text, text may be a command)
 */
export function js8Frames({ kind, from, grid, to, text = "" }) {
  let frames;
  if (kind === "hb" || kind === "cq") {
    frames = [heartbeatFrame(from, grid, kind === "cq")];
  } else {
    const t = String(text).trim().toUpperCase();
    const m = t.match(/^(SNR\??|[A-Z0-9 ?]+?)(?:\s+([+-]?\d{1,2}))?$/);
    const cmdText = m && JS8_SIMPLE_CMDS.includes(m[1]) ? m[1] : null;
    if (cmdText) {
      const cmd = CMD_OF.get(cmdText);
      let extra = 0;
      if (SNR_CMDS.has(cmd) && m[2] !== undefined) extra = Math.max(-30, Math.min(31, parseInt(m[2], 10))) + 31;
      const d = directedFrame(from, to, cmd, extra);
      frames = d ? [d] : null;
    } else {
      const d = directedFrame(from, to, 31); // " ": free text follows
      frames = d ? [d, ...dataFrames(t)] : null;
    }
  }
  if (!frames || frames.some((f) => !f || f.length !== 72)) return null;
  return frames.map((bits, i) => ({
    bits,
    i3bit: (i === 0 ? I3_FIRST : 0) | (i === frames.length - 1 ? I3_LAST : 0),
  }));
}

/** 72 frame bits + i3bit -> the 10 payload bytes modules/js8.js decodes. */
export function payloadBytes(frame) {
  const all = [...frame.bits, (frame.i3bit >> 2) & 1, (frame.i3bit >> 1) & 1, frame.i3bit & 1];
  const out = new Uint8Array(10);
  all.forEach((b, i) => { if (b) out[i >> 3] |= 0x80 >> (i & 7); });
  return { all, bytes: out };
}

// ── Tones (wasm) and audio ────────────────────────────────────────────────
let _wasm = null;
async function wasm() {
  if (_wasm) return _wasm;
  const bytes = await (await fetch("/decoders/js8.wasm")).arrayBuffer();
  const env = new Proxy({}, { get: () => () => 0 });
  const { instance } = await WebAssembly.instantiate(bytes, { env, wasi_snapshot_preview1: env });
  if (instance.exports._initialize) instance.exports._initialize();
  _wasm = instance.exports;
  return _wasm;
}

export async function js8Tones(frame, submode) {
  const ex = await wasm();
  const { all } = payloadBytes(frame);
  const pp = ex.malloc(80), tp = ex.malloc(80);
  try {
    new Uint8Array(ex.memory.buffer, pp, 75).set(all);
    const n = ex.js8_encode_payload(pp, submode, tp);
    return n === 79 ? Array.from(new Uint8Array(ex.memory.buffer, tp, 79)) : null;
  } finally { ex.free(pp); ex.free(tp); }
}

/** 79 tones -> CPFSK at 12 kHz, tone 0 at audioHz. */
export function js8Audio(tones, submode, audioHz = 1500, sampleRate = 12000) {
  const sm = JS8_SUBMODES[submode];
  const spacing = 12000 / sm.nsps;
  const nsps = Math.round(sm.nsps * sampleRate / 12000);
  const out = new Float32Array(tones.length * nsps);
  let phase = 0, n = 0;
  for (const t of tones) {
    const step = 2 * Math.PI * (audioHz + t * spacing) / sampleRate;
    for (let i = 0; i < nsps; i++) { out[n++] = Math.sin(phase); phase += step; if (phase > 2 * Math.PI) phase -= 2 * Math.PI; }
  }
  const r = Math.round(0.005 * sampleRate);
  for (let i = 0; i < r; i++) { out[i] *= i / r; out[out.length - 1 - i] *= i / r; }
  return out;
}
