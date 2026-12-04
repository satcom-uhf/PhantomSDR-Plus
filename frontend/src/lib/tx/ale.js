// ALE 2G transmit (rig station), MIL-STD-188-141A, the inverse of ale.js:
//   word  = 3-bit preamble + three 7-bit characters (24 bits)
//   -> two Golay(24,12) codewords (the second with its parity inverted),
//      bit-interleaved, plus a stuff bit = 49 bits
//   -> sent three times in a row = 147 bits = 49 tones of 8 ms (392 ms)
//   -> 8 phase-continuous tones 750 ... 2500 Hz, 3 bits each, Gray coded.
//
// Calls are built as the standard has them: an address is 3-character words
// ('@' padding), the first with its role (TO / TIS / TWAS), the rest DATA,
// REP, DATA ... A call repeats "TO address" through the scan time, can carry
// an AMD text message (CMD word, then DATA/REP), and ends "TIS own address".
// A sounding repeats "TWAS own address" (or TIS: "accepting calls").

import { golayEncode } from "../../ale.js";

export const PRE = { DATA: 0, THRU: 1, TO: 2, TWAS: 3, FROM: 4, TIS: 5, CMD: 6, REP: 7 };
const GRAY = [0, 1, 3, 2, 6, 7, 5, 4];
const TONE_OF = GRAY.reduce((m, v, t) => ((m[v] = t), m), []);
const WORD_S = 0.392;

/** Address -> valid ALE address (A-Z 0-9 only, max 15), or null. */
export function aleAddress(a) {
  const s = String(a || "").toUpperCase().replace(/[^A-Z0-9]/g, "");
  return s.length >= 1 && s.length <= 15 ? s : null;
}

function word(pre, s3) {
  const c = (i) => s3.charCodeAt(i) & 0x7f;
  return ((pre & 7) << 21) | (c(0) << 14) | (c(1) << 7) | c(2);
}

/** 3-char chunks of text, padded with `pad`, first with `first`, then DATA/REP. */
function chunks(text, first, pad) {
  const t = text.padEnd(Math.ceil(text.length / 3) * 3, pad);
  const out = [];
  for (let i = 0; i < t.length; i += 3) out.push(word(i === 0 ? first : (i / 3) % 2 ? PRE.DATA : PRE.REP, t.slice(i, i + 3)));
  return out;
}

export const addressWords = (addr, role) => chunks(aleAddress(addr), role, "@");

/** AMD text: ASCII 0x20-0x5F (capitals, figures, punctuation), max 90 characters. */
export function amdWords(text) {
  const t = String(text || "").toUpperCase().replace(/[^\x20-\x5f]/g, "").slice(0, 90);
  return t ? chunks(t, PRE.CMD, " ") : [];
}

/** One 24-bit word -> its 49 tones' worth of bits (147 = 3 copies of 49). */
function wordBits(w) {
  const a = golayEncode((w >>> 12) & 0xfff);
  const b = golayEncode(w & 0xfff) ^ 0xfff;
  const bits = new Uint8Array(49);
  for (let j = 0; j < 24; j++) { bits[2 * j] = (a >>> (23 - j)) & 1; bits[2 * j + 1] = (b >>> (23 - j)) & 1; }
  return bits; // bits[48] = stuff bit 0
}

export function aleTones(words) {
  const tones = [];
  for (const w of words) {
    const b = wordBits(w);
    const all = [...b, ...b, ...b];
    for (let i = 0; i < 147; i += 3) tones.push(TONE_OF[(all[i] << 2) | (all[i + 1] << 1) | all[i + 2]]);
  }
  return tones;
}

/** Words -> Float32 audio (8 ms tones, continuous phase). */
export function aleAudio(words, sampleRate = 12000) {
  const tones = aleTones(words);
  const sps = 0.008 * sampleRate;
  const out = new Float32Array(Math.round(tones.length * sps));
  let ph = 0, k = 0;
  tones.forEach((t, i) => {
    const w = 2 * Math.PI * (750 + 250 * t) / sampleRate;
    const end = Math.round((i + 1) * sps);
    while (k < end) { out[k++] = 0.9 * Math.sin(ph); ph += w; if (ph > 2 * Math.PI) ph -= 2 * Math.PI; }
  });
  const r = Math.round(0.002 * sampleRate);
  for (let i = 0; i < r; i++) { out[i] *= i / r; out[out.length - 1 - i] *= i / r; }
  return out;
}

const repeatFor = (seq, seconds) => {
  const n = Math.max(1, Math.ceil(seconds / (seq.length * WORD_S)));
  return Array.from({ length: n }, () => seq).flat();
};

/** A sounding: "TWAS me" (or TIS: accepting calls) for `seconds`. */
export function aleSounding(me, { seconds = 4, tis = false } = {}) {
  if (!aleAddress(me)) return null;
  return repeatFor(addressWords(me, tis ? PRE.TIS : PRE.TWAS), seconds);
}

/** An individual call: scan "TO dx" for scanSeconds, the leading call, [AMD], "TIS me". */
export function aleCall(dx, me, { scanSeconds = 4, amd = "" } = {}) {
  if (!aleAddress(dx) || !aleAddress(me)) return null;
  const to = addressWords(dx, PRE.TO);
  return [...repeatFor(to, scanSeconds), ...to, ...amdWords(amd), ...addressWords(me, PRE.TIS)];
}

export const aleSeconds = (words) => words.length * WORD_S;
