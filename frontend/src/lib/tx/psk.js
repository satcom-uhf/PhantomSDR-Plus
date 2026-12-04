// PSK transmit (rig station): BPSK31/63/125 and QPSK31/63/125, following
// fldigi's psk.cxx transmitter: varicode with "00" between characters, a
// preamble of phase reversals for the receiver's DCD and clock, QPSK through
// the rate-1/2 K=5 convolutional encoder (polys 0x17, 0x19) and (4 - sym) & 3,
// the raised-cosine symbol shaping (tx_shape), I·cos + Q·sin at the carrier.
// The same modulator as ~/sdr-shots/scripts/psk-modes-test.mjs, which
// psk31.js decodes word for word.

import { VARICODE, PSK_MODES } from "../../psk31.js";
import { ConvEncoder } from "../../fldigiFec.js";

const SVP = Array.from({ length: 16 }, (_, k) => {
  const a = Math.PI + k * Math.PI / 8;
  return [Math.cos(a), Math.sin(a)];
});

/**
 * @param {string} text
 * @param {object} o { mode='bpsk31', centerHz=1000, sampleRate=12000 }
 * @returns {Float32Array} audio, peak about 1
 */
export function pskAudio(text, o = {}) {
  const sr = o.sampleRate || 12000;
  const mode = PSK_MODES.find((m) => m.key === (o.mode || "bpsk31") && !m.browser) || PSK_MODES[0];
  const symbollen = Math.round(sr / mode.baud);
  const enc = mode.qpsk ? new ConvEncoder(5, 0x17, 0x19) : null;
  const syms = [];
  const txBit = (bit) => syms.push(mode.qpsk ? enc.encode(bit) & 3 : bit << 1);
  // Preamble: reversals (zeros) for DCD and the symbol clock: 3 s at 31.25 Bd,
  // 2 s faster. Measured against psk31.js: ~1 s (fldigi's 32 bits at 31.25 Bd)
  // lost the first word in BPSK31 and a letter in BPSK63; 2 s still the first
  // letter in BPSK31.
  const pre = Math.round((mode.baud < 40 ? 3.0 : 2.0) * mode.baud);
  for (let i = 0; i < pre; i++) txBit(0);
  for (const ch of String(text).replace(/\r?\n/g, "\r\n")) {
    const code = VARICODE[ch.charCodeAt(0)];
    if (!code) continue;
    for (const b of code) txBit(b === "1" ? 1 : 0);
    txBit(0); txBit(0);
  }
  // Postamble: reversals, then the steady carrier fldigi ends on (flushes the
  // QPSK encoder too).
  const post = Math.round(1.0 * mode.baud);
  for (let i = 0; i < post; i++) txBit(0);
  for (let i = 0; i < post; i++) txBit(1);

  const out = new Float32Array(syms.length * symbollen);
  let prev = [1, 0], phase = 0, n = 0;
  const dphi = 2 * Math.PI * (o.centerHz || 1000) / sr;
  for (let sym of syms) {
    if (mode.qpsk) sym = (4 - sym) & 3;
    sym *= 4;
    const v = SVP[sym & 15];
    const cur = [prev[0] * v[0] - prev[1] * v[1], prev[0] * v[1] + prev[1] * v[0]];
    for (let i = 0; i < symbollen; i++, n++) {
      const a = 0.5 * Math.cos(Math.PI * i / symbollen) + 0.5;
      const iv = a * prev[0] + (1 - a) * cur[0];
      const qv = a * prev[1] + (1 - a) * cur[1];
      out[n] = iv * Math.cos(phase) + qv * Math.sin(phase);
      phase += dphi;
    }
    prev = cur;
  }
  // Fade the carrier out over the last symbol: no click at key-up.
  for (let i = 0; i < symbollen; i++) out[out.length - 1 - i] *= i / symbollen;
  return out;
}
