// MT63 transmit (rig station): text -> 7-bit codes -> Walsh -> interleave ->
// differential BPSK on 64 carriers -> audio. The inverse of mt63.js (a port of
// Jalocha SP9VRC's receiver in fldigi), using its tables:
//
//   * a character is one 64-point Walsh function: code c < 64 is -W[c],
//     c >= 64 is +W[c-64] (the receiver's "max -> c+64, min -> c");
//   * carrier i carries its bit of a character d_i symbols earlier than the
//     others, d_i from the interleave pattern (short 32 / long 64 symbols);
//   * a bit is a phase flip (0 = keep the phase) of a continuous carrier;
//   * every symbol is a burst of the 512-sample symbol shape, one every 200
//     samples, at the mode's decimated rate (1, 2 or 4 kHz); odd carriers run
//     half a symbol (100 samples) after the even ones.
//
// The carriers sit at bins first + 4i of the 512-point FFT, exactly where the
// receiver looks: the lowest at 500 Hz for the default centre.

import { MT63_MODES, MT63_SYMBOL_SHAPE, MT63_SHORT_INTLV, MT63_LONG_INTLV, walshInvTrans, mt63DefaultCenter } from "../../mt63.js";

const C = 64, SEP = 200, W = 512, CARR_SEP = 4;

function geometry(mode, centerHz) {
  const bw = mode.bw;
  let first, fsDec;
  if (bw === 500) { first = Math.floor((centerHz - bw / 2) * 256 / 500 + 0.5); fsDec = 1000; }
  else if (bw === 1000) { first = Math.floor((centerHz - bw / 2) * 128 / 500 + 0.5); fsDec = 2000; }
  else { first = Math.floor((centerHz - bw / 2) * 64 / 500 + 0.5); fsDec = 4000; }
  return { first, fsDec };
}

// Walsh vectors for all 128 codes, as +-1 per carrier.
let WALSH = null;
function walshVec(code) {
  if (!WALSH) {
    WALSH = [];
    for (let c = 0; c < 128; c++) {
      const v = new Float64Array(C);
      v[c & 63] = c >= 64 ? 1 : -1;
      walshInvTrans(v, C);
      WALSH.push(Int8Array.from(v, (x) => (x > 0 ? 1 : -1)));
    }
  }
  return WALSH[code];
}

/** Text -> codes (CR for a new line, 8-bit via the 127 escape), idle = 0. */
export function mt63Codes(text) {
  const out = [];
  for (const ch of String(text).replace(/\r\n?/g, "\n")) {
    let c = ch === "\n" ? 13 : ch.charCodeAt(0);
    if (c > 255) continue;
    if (c >= 128) { out.push(127); c -= 128; }
    if (c < 8 && c !== 0) continue;
    out.push(c);
  }
  return out;
}

/**
 * Text -> Float32 audio.
 * @param {object} o { mode='mt63-1000l', centerHz, sampleRate=12000 }
 */
export function mt63Audio(text, o = {}) {
  const m = MT63_MODES.find((x) => x.key === o.mode) || MT63_MODES[3];
  const sr = o.sampleRate || 12000;
  const center = Number(o.centerHz) || mt63DefaultCenter(m.key);
  const { first, fsDec } = geometry(m, center);
  const intlv = m.long ? 64 : 32;
  const patt = m.long ? MT63_LONG_INTLV : MT63_SHORT_INTLV;
  const d = new Int32Array(C);
  for (let p = 0, i = 0; i < C; i++) { d[i] = p; p += patt[i]; if (p >= intlv) p -= intlv; }

  // Idle before (the receiver locks on it) and after (it flushes the
  // interleaver and the receiver's own pipeline).
  const lead = 2 * intlv, tail = intlv + 40;
  const codes = [...new Array(lead).fill(0), ...mt63Codes(text), ...new Array(tail).fill(0)];
  const nSym = codes.length + intlv + 1;

  // Carrier amplitudes, +-1 per symbol, differentially encoded.
  const amp = Array.from({ length: C }, () => new Int8Array(nSym));
  for (let i = 0; i < C; i++) {
    let a = 1;
    for (let t = 0; t < nSym; t++) {
      const j = t - intlv + d[i];           // the character carrier i sends now
      const bit = j >= 0 && j < codes.length ? walshVec(codes[j])[i] : walshVec(0)[i];
      if (bit < 0) a = -a;
      amp[i][t] = a;
    }
  }

  const durDec = (nSym - 1) * SEP + W + SEP / 2;
  const n = Math.ceil(durDec / fsDec * sr);
  const out = new Float32Array(n);
  const env = new Float32Array(n);
  const shape = MT63_SYMBOL_SHAPE;
  for (let i = 0; i < C; i++) {
    const f = (first + CARR_SEP * i) * fsDec / W;
    const off = (i & 1) ? SEP / 2 : 0;
    env.fill(0);
    for (let t = 0; t < nSym; t++) {
      const a = amp[i][t];
      const s0 = (t * SEP + off) / fsDec * sr;     // burst start, output samples
      const k0 = Math.max(0, Math.ceil(s0)), k1 = Math.min(n, Math.floor(s0 + W / fsDec * sr));
      for (let k = k0; k < k1; k++) {
        const u = (k - s0) * fsDec / sr;           // position in the shape
        const ui = Math.floor(u), fr = u - ui;
        const v = ui + 1 < W ? shape[ui] * (1 - fr) + shape[ui + 1] * fr : shape[W - 1];
        env[k] += a * v;
      }
    }
    // Quadratic (Newman) starting phases keep the 64-carrier peak down.
    const ph0 = Math.PI * i * i / C, w = 2 * Math.PI * f / sr;
    for (let k = 0; k < n; k++) out[k] += env[k] * Math.cos(w * k + ph0);
  }
  let peak = 0;
  for (let k = 0; k < n; k++) peak = Math.max(peak, Math.abs(out[k]));
  const g = peak > 0 ? 0.9 / peak : 1;
  for (let k = 0; k < n; k++) out[k] *= g;
  return out;
}
