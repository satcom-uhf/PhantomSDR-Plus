// WSPR transmit (rig station): callsign, 4-character locator and power in
// dBm -> the 162-symbol 4-FSK WSPR-2 frame (WSPR 2.0 / WSJT-X genwspr):
// 50-bit message, K=32 r=1/2 convolutional code (the Layland-Lushbaugh
// polynomials 0xF2D05351, 0xE4613C47), bit-reversal interleaving, merged with
// the sync vector the receiver (modules/wspr.js) uses. Tones 12000/8192 Hz
// apart, 8192/12000 s each: 110.6 s, sent from second 1 of an even minute.

import { WSPR_SYNC } from "../../modules/wspr.js";

export const WSPR_SYMBOL_S = 8192 / 12000;
export const WSPR_SPACING_HZ = 12000 / 8192;
export const WSPR_POWERS = [0, 3, 7, 10, 13, 17, 20, 23, 27, 30, 33, 37, 40, 43, 47, 50, 53, 57, 60];

const cv = (c) => (c >= "0" && c <= "9" ? c.charCodeAt(0) - 48 : c === " " ? 36 : c.charCodeAt(0) - 55);

/** Plain callsign of up to 6 characters with a digit in 3rd place (after padding). */
export function wsprCallOk(call) {
  let c = String(call).toUpperCase().trim();
  if (c.length >= 2 && /[0-9]/.test(c[1]) && !/[0-9]/.test(c[2] || "")) c = " " + c;
  return /^[A-Z0-9 ][A-Z0-9][0-9][A-Z ]{0,3}$/.test(c) && c.trim().length <= 6;
}

/** 162 channel symbols (0..3), or null when the message cannot be sent. */
export function wsprSymbols(callIn, gridIn, dbm) {
  let call = String(callIn).toUpperCase().trim();
  const grid = String(gridIn).toUpperCase().slice(0, 4);
  if (!wsprCallOk(call) || !/^[A-R]{2}[0-9]{2}$/.test(grid)) return null;
  if (!/[0-9]/.test(call[2] || "")) call = " " + call;
  call = call.padEnd(6, " ");
  // Callsign: 28 bits.
  let n = cv(call[0]);
  n = n * 36 + cv(call[1]);
  n = n * 10 + cv(call[2]);
  n = n * 27 + (cv(call[3]) - 10);
  n = n * 27 + (cv(call[4]) - 10);
  n = n * 27 + (cv(call[5]) - 10);
  // Locator + power: 22 bits.
  const g = (i) => grid.charCodeAt(i);
  let m = (179 - 10 * (g(0) - 65) - (g(2) - 48)) * 180 + 10 * (g(1) - 65) + (g(3) - 48);
  const p = WSPR_POWERS.reduce((a, b) => (Math.abs(b - dbm) < Math.abs(a - dbm) ? b : a), 0);
  m = m * 128 + p + 64;
  const c = new Uint8Array(11);
  c[0] = (n >>> 20) & 255; c[1] = (n >>> 12) & 255; c[2] = (n >>> 4) & 255;
  c[3] = ((n & 15) << 4) | ((m >>> 18) & 15);
  c[4] = (m >>> 10) & 255; c[5] = (m >>> 2) & 255; c[6] = (m & 3) << 6;
  // Convolutional code: 81 input bits (50 + 31 tail), 162 out.
  const parity = (x) => { x ^= x >>> 16; x ^= x >>> 8; x ^= x >>> 4; x ^= x >>> 2; x ^= x >>> 1; return x & 1; };
  const coded = [];
  let reg = 0;
  for (let i = 0; i < 81; i++) {
    const bit = (c[i >> 3] >> (7 - (i & 7))) & 1;
    reg = ((reg << 1) | bit) >>> 0;
    coded.push(parity((reg & 0xf2d05351) >>> 0), parity((reg & 0xe4613c47) >>> 0));
  }
  // Interleave: bit-reversed 8-bit addresses below 162.
  const inter = new Array(162);
  let k = 0;
  for (let i = 0; i < 256 && k < 162; i++) {
    let j = 0;
    for (let b = 0; b < 8; b++) if (i & (1 << b)) j |= 1 << (7 - b);
    if (j < 162) inter[j] = coded[k++];
  }
  return inter.map((d, i) => WSPR_SYNC[i] + 2 * d);
}

/** Symbols -> continuous-phase 4-FSK audio, tone 0 at f0Hz - 1.5 spacings. */
export function wsprAudio(symbols, centerHz = 1500, sampleRate = 12000) {
  const nsps = Math.round(WSPR_SYMBOL_S * sampleRate);
  const out = new Float32Array(symbols.length * nsps);
  let phase = 0, n = 0;
  const f0 = centerHz - 1.5 * WSPR_SPACING_HZ;
  for (const s of symbols) {
    const step = 2 * Math.PI * (f0 + s * WSPR_SPACING_HZ) / sampleRate;
    for (let i = 0; i < nsps; i++) { out[n++] = Math.sin(phase); phase += step; if (phase > 2 * Math.PI) phase -= 2 * Math.PI; }
  }
  const r = Math.round(0.01 * sampleRate);
  for (let i = 0; i < r; i++) { out[i] *= i / r; out[out.length - 1 - i] *= i / r; }
  return out;
}
