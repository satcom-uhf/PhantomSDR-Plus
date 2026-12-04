// THROB / THROBX transmit (rig station): text -> one symbol per character
// -> two tones sounding together, pulse shaped. The inverse of throb.js (a
// port of fldigi's throb.cxx), with fldigi's tables and pulses.
//
// THROB: capitals, figures and a few marks; ? @ = and newline go as SHIFT
// (pair 4-6) followed by a pair of their own. THROBX: a larger set, and space
// / idle are two symbols that swap after each use, as fldigi sends them.

import { THROB_MODES, THROB_CHARS, THROBX_CHARS, throbPair, throbPulse } from "../../throb.js";

const RATE = 8000; // THROB_SAMPLE_RATE: symbol lengths are counted at 8 kHz

const SHIFTED = { "?": 20, "@": 13, "=": 9, "\n": 0 }; // THROB: pair index after SHIFT
const THROB_SHIFT = 5;
const THROB_IDLE = 0;
const THROB_SPACE = 44;

/** Text -> symbol (pair) indices for the mode. */
export function throbSymbols(text, modeKey) {
  const m = THROB_MODES.find((x) => x.key === modeKey) || THROB_MODES[1];
  const out = [];
  const t = String(text).toUpperCase().replace(/\r/g, "");
  if (!m.x) {
    const idle = (k) => { for (let i = 0; i < k; i++) out.push(THROB_IDLE); };
    idle(4);
    for (const ch of t) {
      if (ch === " ") { out.push(THROB_SPACE); continue; }
      if (SHIFTED[ch] !== undefined) { out.push(THROB_SHIFT, SHIFTED[ch]); continue; }
      const i = THROB_CHARS.indexOf(ch);
      if (i > 0 && THROB_CHARS[i] !== "\0") out.push(i);
    }
    idle(4);
    return out;
  }
  // THROBX: idle 0, space 1, swapped after every use (fldigi flip_syms).
  let idlesym = 0, spacesym = 1;
  const flip = () => { const s = idlesym; idlesym = spacesym; spacesym = s; };
  const idle = (k) => { for (let i = 0; i < k; i++) { out.push(idlesym); flip(); } };
  idle(4);
  for (const ch of t) {
    if (ch === " ") { out.push(spacesym); flip(); continue; }
    const i = THROBX_CHARS.indexOf(ch);
    if (i > 1) out.push(i);
  }
  idle(4);
  return out;
}

/**
 * Text -> Float32 audio.
 * @param {object} o { mode='throb2', centerHz=1000, sampleRate=12000 }
 */
export function throbAudio(text, o = {}) {
  const m = THROB_MODES.find((x) => x.key === o.mode) || THROB_MODES[1];
  const sr = o.sampleRate || 12000;
  const fc = Number(o.centerHz) || 1000;
  const syms = throbSymbols(text, m.key);
  const pulse8k = throbPulse(m.key);
  const L = Math.round(m.symlen * sr / RATE);
  const out = new Float32Array(syms.length * L);
  let n = 0;
  for (const s of syms) {
    const [t1, t2] = throbPair(m.key, s);
    const w1 = 2 * Math.PI * (fc + m.freqs[t1]) / sr;
    const w2 = 2 * Math.PI * (fc + m.freqs[t2]) / sr;
    for (let i = 0; i < L; i++) {
      const p = pulse8k[Math.min(pulse8k.length - 1, Math.floor(i * RATE / sr))];
      // fldigi: the two tones start in phase at every symbol.
      out[n++] = 0.9 * p * (Math.cos(w1 * i) + Math.cos(w2 * i)) / 2;
    }
  }
  return out;
}
