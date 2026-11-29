// Transmitters for the FLDIGI window's MFSK family (rig station):
// MFSK16/32/64, Olivia, Contestia, DominoEX and THOR. Each is the mirror of
// the receiver in this project (mfsk.js, olivia.js, ifk.js) and of fldigi's
// transmit side; MFSK, Olivia and Contestia are the test modulators that
// ~/sdr-shots/scripts/{mfsk,olivia,contestia}-test.mjs prove against the
// receivers, moved here unchanged apart from the noise.

import { MFSK_MODES, MFSK_VARICODE, Interleaver, CONV_OUTPUT, grayEncode } from "../../mfsk.js";
import { IFHT, grayCode } from "../../olivia.js";
import { DOMINOEX_MODES, THOR_MODES, dominoVaricode } from "../../ifk.js";
import { ConvEncoder } from "../../fldigiFec.js";

const RATE = 12000;

function fsk(tonesHz, secondsPerSymbol, sampleRate, amp = 1) {
  const sps = secondsPerSymbol * sampleRate;
  const out = new Float32Array(Math.ceil(tonesHz.length * sps));
  let phase = 0, n = 0;
  for (let s = 0; s < tonesHz.length; s++) {
    const end = Math.min(out.length, Math.round((s + 1) * sps));
    const step = 2 * Math.PI * tonesHz[s] / sampleRate;
    while (n < end) { out[n++] = amp * Math.cos(phase); phase += step; if (phase > 2 * Math.PI) phase -= 2 * Math.PI; }
  }
  const r = Math.round(0.005 * sampleRate);
  for (let i = 0; i < r && i < out.length; i++) { out[i] *= i / r; out[out.length - 1 - i] *= i / r; }
  return out;
}

// ── MFSK16 / 32 / 64 (mfsk.cxx) ─────────────────────────────────────────────
const MFSK_PREAMBLE = { mfsk16: 107, mfsk32: 107, mfsk64: 180 };

export function mfskAudio(text, { mode = "mfsk16", centerHz = 1500, sampleRate = RATE } = {}) {
  const m = MFSK_MODES.find((x) => x.key === mode) || MFSK_MODES[0];
  const inlv = new Interleaver(4, m.depth, true);
  let shreg = 0, bitshreg = 0, bitstate = 0;
  const syms = [];
  const sendbit = (bit, emit = true) => {
    shreg = ((shreg << 1) | (bit ? 1 : 0)) & 0x7f;
    const data = CONV_OUTPUT[shreg];
    for (let i = 0; i < 2; i++) {
      bitshreg = (bitshreg << 1) | ((data >> i) & 1);
      if (++bitstate === 4) {
        const a = [(bitshreg >> 3) & 1, (bitshreg >> 2) & 1, (bitshreg >> 1) & 1, bitshreg & 1];
        inlv.symbols(a);
        const v = (a[0] << 3) | (a[1] << 2) | (a[2] << 1) | a[3];
        if (emit) syms.push(grayEncode(v & 15));
        bitstate = 0; bitshreg = 0;
      }
    }
  };
  const sendchar = (c) => { for (const b of MFSK_VARICODE[c] || "") sendbit(b === "1" ? 1 : 0); };
  const pre = MFSK_PREAMBLE[m.key] || 107;
  for (let k = 0; k < pre; k++) sendbit(0, false);
  for (let i = 0; i < Math.floor(pre / 3); i++) sendbit(0);
  sendchar(13); sendchar(2); sendchar(13);
  for (const ch of String(text)) sendchar(ch.charCodeAt(0) & 0xff);
  sendchar(13); sendchar(4); sendchar(13);
  sendbit(1);
  for (let i = 0; i < pre; i++) sendbit(0);
  const spacing = 8000 / m.symlen;
  const bw = 15 * spacing;
  return fsk(syms.map((s) => centerHz - bw / 2 + s * spacing), 1 / spacing, sampleRate);
}

// ── Olivia and Contestia (MFSK_Encoder) ─────────────────────────────────────
function walshBlock(codes, bps, N, shift, scrambleNeg) {
  const out = new Uint8Array(N);
  const buf = new Float32Array(N);
  for (let fb = 0; fb < bps; fb++) {
    const ch = codes[fb] || 0;
    buf.fill(0);
    if (ch < N) buf[ch] = 1; else buf[ch - N] = -1;
    IFHT(buf, N);
    let codeBit = (fb * shift) & (N - 1);
    for (let t = 0; t < N; t++) {
      if (scrambleNeg(codeBit)) buf[t] = -buf[t];
      codeBit = (codeBit + 1) & (N - 1);
    }
    let rotate = 0;
    for (let t = 0; t < N; t++) {
      if (buf[t] < 0) { let bit = fb + rotate; if (bit >= bps) bit -= bps; out[t] |= 1 << bit; }
      if (++rotate >= bps) rotate -= bps;
    }
  }
  return out;
}

const OLIVIA_HI = 0xE257E6D0 >>> 0, OLIVIA_LO = 0x291574EC >>> 0;
const oliviaNeg = (b) => (((b < 32 ? OLIVIA_LO : OLIVIA_HI) >>> (b & 31)) & 1) === 1;
const CONTESTIA_CODE = 0xEDB88320 >>> 0;
const contestiaNeg = (b) => ((CONTESTIA_CODE >>> b) & 1) === 1;

function contestiaCode(ch) {
  let c = ch.charCodeAt(0);
  if (c >= 97 && c <= 122) c -= 32;
  if (c === 32) return 59;
  if (c === 13) return 60;
  if (c === 10) return 0;
  if (c >= 33 && c <= 90) return c - 32;
  if (c === 8) return 61;
  return 63 - 32; // '?'
}

/** Olivia (contestia=false) or Contestia: tones 4..64, bandwidth 125..2000 Hz. */
export function oliviaAudio(text, { tones = 8, bandwidth = 250, centerHz = 1500, contestia = false, sampleRate = RATE } = {}) {
  const bps = Math.round(Math.log2(tones));
  const symbolLen = 1 << (bps + 7 - Math.round(Math.log2(bandwidth / 125)));
  const binHz = 8000 / symbolLen;
  const N = contestia ? 32 : 64;
  const fcOffset = contestia ? bandwidth / 2 : bandwidth * (1 - 0.5 / tones) / 2;
  const firstCarrier = Math.floor((symbolLen / 16) * ((centerHz - fcOffset) / 500)) + 1;
  const str = String(text).replace(/\r?\n/g, "\r");
  const codes = contestia ? [...str].map(contestiaCode) : [...str].map((c) => c.charCodeAt(0) & 0x7f);
  while (codes.length % bps) codes.push(0);
  const symbols = [];
  const push = (b) => { for (const s of walshBlock(b, bps, N, contestia ? 5 : 13, contestia ? contestiaNeg : oliviaNeg)) symbols.push(s); };
  // No preamble in Olivia/Contestia: idle blocks let the receiver find sync.
  for (let i = 0; i < 4; i++) push(new Uint8Array(bps));
  for (let i = 0; i < codes.length; i += bps) push(codes.slice(i, i + bps));
  for (let i = 0; i < 6; i++) push(new Uint8Array(bps));
  return fsk(symbols.map((s) => (firstCarrier + 2 * grayCode(s)) * binHz), (symbolLen >> 1) / 8000, sampleRate);
}

// ── DominoEX and THOR (IFK+) ────────────────────────────────────────────────
const NUMTONES = 18;

/** family 'dominoex' | 'thor', mode a key of DOMINOEX_MODES / THOR_MODES. */
export function ifkAudio(text, { family = "dominoex", mode, centerHz = 1500, sampleRate = RATE } = {}) {
  const thor = family === "thor";
  const list = thor ? THOR_MODES : DOMINOEX_MODES;
  const m = list.find((x) => x.key === mode) || list.find((x) => /16$/.test(x.key)) || list[0];
  const spacing = m.sr * m.ds / m.symlen;
  const bw = NUMTONES * spacing;
  const nibbles = [];
  if (thor) {
    const enc = m.k === 15 ? new ConvEncoder(15, 0o44735, 0o63057) : new ConvEncoder(7, 0x6d, 0x4f);
    const inlv = new Interleaver(4, m.depth, true);
    let bitshreg = 0, bitstate = 0;
    const sendbit = (bit, emit = true) => {
      const data = enc.encode(bit);
      for (let i = 0; i < 2; i++) {
        bitshreg = (bitshreg << 1) | ((data >> i) & 1);
        if (++bitstate === 4) {
          const a = [(bitshreg >> 3) & 1, (bitshreg >> 2) & 1, (bitshreg >> 1) & 1, bitshreg & 1];
          inlv.symbols(a);
          if (emit) nibbles.push((a[0] << 3) | (a[1] << 2) | (a[2] << 1) | a[3]);
          bitstate = 0; bitshreg = 0;
        }
      }
    };
    const sendchar = (c) => { for (const b of MFSK_VARICODE[c] || "") sendbit(b === "1" ? 1 : 0); };
    // As fldigi's thor.cxx tx_process: Clearbits() (1400 steps through the
    // interleaver, not keyed), 16 symbols of tone step 0, an idle (NUL), then
    // CR STX CR, the text, CR EOT CR, and flushlength idles (4, or 40 for the
    // K=15 modes) - idles, not bare zeros, so the far end's varicode decoder
    // sees every character close.
    const clear = enc.encode(0);
    for (let k = 0; k < 1400; k++) {
      for (let i = 0; i < 2; i++) {
        bitshreg = (bitshreg << 1) | ((clear >> i) & 1);
        if (++bitstate === 4) {
          const a = [(bitshreg >> 3) & 1, (bitshreg >> 2) & 1, (bitshreg >> 1) & 1, bitshreg & 1];
          inlv.symbols(a);
          bitstate = 0; bitshreg = 0;
        }
      }
    }
    for (let i = 0; i < 16; i++) nibbles.push(0);
    sendchar(0);
    sendchar(13); sendchar(2); sendchar(13);
    for (const ch of String(text).replace(/\r?\n/g, "\r")) sendchar(ch.charCodeAt(0) & 0xff);
    sendchar(13); sendchar(4); sendchar(13);
    // Idles until the receiver's deinterleaver (4 x 4 x depth bits) and Viterbi
    // traceback (45 / 180 bits) have both emptied - fldigi's own flushlength
    // (4 / 40 idles) left our receiver short of the last characters.
    const flushTo = nibbles.length + Math.ceil((16 * m.depth + (m.k === 15 ? 180 : 45)) / 2) + 8;
    let idles = 0;
    while (nibbles.length < flushTo || idles < (m.k === 15 ? 40 : 4)) { sendchar(0); idles++; }
  } else {
    const sendchar = (c) => { for (const v of dominoVaricode(c & 0x1ff)) nibbles.push(v); };
    // CR framing (a NUL prints on the far end); a few CRs let it lock first.
    for (let i = 0; i < 3; i++) sendchar(13);
    for (const ch of String(text).replace(/\r?\n/g, "\r")) sendchar(ch.charCodeAt(0) & 0xff);
    for (let i = 0; i < 3; i++) sendchar(13);
  }
  // IFK+: each nibble is a step of 2 + nibble tones from the previous one.
  let prev = 0;
  const hz = nibbles.map((v) => {
    const tone = (prev + 2 + v) % NUMTONES;
    prev = tone;
    return centerHz - bw / 2 + (tone + 0.5) * spacing;
  });
  return fsk(hz, m.symlen / m.sr, sampleRate);
}
