// RTTY transmit (rig station): text -> continuous-phase FSK audio.
//
// ITA2 / Baudot, 5 data bits, 1 start bit, 1.5 stop bits (the "5N1.5" the
// receiver in fsk.js reads), LTRS/FIGS shifts with unshift-on-space (the
// shift is sent again after a space when the next character needs FIGS,
// since most receivers fall back to letters on a space). Mark is the HIGHER
// audio tone, the amateur convention in USB; `inverted` swaps them.

// The same tables as fsk.js's receiver (KiwiFSKDecoder._FSK_ITA2_*).
const LTRS = {
  E: 0x01, "\n": 0x02, A: 0x03, " ": 0x04, S: 0x05, I: 0x06, U: 0x07, "\r": 0x08, D: 0x09, R: 0x0a,
  J: 0x0b, N: 0x0c, F: 0x0d, C: 0x0e, K: 0x0f, T: 0x10, Z: 0x11, L: 0x12, W: 0x13, H: 0x14, Y: 0x15,
  P: 0x16, Q: 0x17, O: 0x18, B: 0x19, G: 0x1a, M: 0x1c, X: 0x1d, V: 0x1e,
};
const FIGS = {
  3: 0x01, "-": 0x03, "'": 0x05, 8: 0x06, 7: 0x07, $: 0x09, 4: 0x0a, ",": 0x0c, "!": 0x0d,
  ":": 0x0e, "(": 0x0f, 5: 0x10, '"': 0x11, ")": 0x12, 2: 0x13, "#": 0x14, 6: 0x15, 0: 0x16,
  1: 0x17, 9: 0x18, "?": 0x19, "&": 0x1a, ".": 0x1c, "/": 0x1d, ";": 0x1e,
};
const SHIFT_LTRS = 0x1f;
const SHIFT_FIGS = 0x1b;

/** Text -> ITA2 codes with the shifts in. Characters ITA2 lacks are dropped. */
export function ita2Codes(text) {
  const out = [SHIFT_LTRS, SHIFT_LTRS];
  let figs = false;
  for (const raw of String(text).toUpperCase().replace(/\r?\n/g, "\r\n")) {
    if (raw === " " || raw === "\r" || raw === "\n") {
      out.push(LTRS[raw]);
      if (raw === " ") figs = false; // unshift on space, as the receivers do
      continue;
    }
    if (LTRS[raw] !== undefined) {
      if (figs) { out.push(SHIFT_LTRS); figs = false; }
      out.push(LTRS[raw]);
    } else if (FIGS[raw] !== undefined) {
      if (!figs) { out.push(SHIFT_FIGS); figs = true; }
      out.push(FIGS[raw]);
    }
  }
  return out;
}

/**
 * @param {string} text
 * @param {object} o  { centerHz=1000, shiftHz=170, baud=45.45, inverted=false,
 *                      sampleRate=12000, leadS=1.0, tailS=0.3 }
 * @returns {Float32Array} unit-amplitude audio
 */
export function rttyAudio(text, o = {}) {
  const sr = o.sampleRate || 12000;
  const baud = o.baud || 45.45;
  const center = o.centerHz || 1000;
  const shift = o.shiftHz || 170;
  const markHz = o.inverted ? center - shift / 2 : center + shift / 2;
  const spaceHz = o.inverted ? center + shift / 2 : center - shift / 2;
  // Bits as (level, length in bit times): idle mark, then start/data/stop.
  const seq = [[1, Math.round((o.leadS ?? 1.0) * baud)]];
  for (const code of ita2Codes(text)) {
    seq.push([0, 1]);
    for (let b = 0; b < 5; b++) seq.push([(code >> b) & 1, 1]);
    seq.push([1, 1.5]);
  }
  seq.push([1, Math.round((o.tailS ?? 0.3) * baud)]);
  const total = seq.reduce((a, [, n]) => a + n, 0);
  const out = new Float32Array(Math.ceil(total * sr / baud));
  let phase = 0, n = 0, t = 0;
  for (const [bit, len] of seq) {
    t += len;
    const end = Math.min(out.length, Math.round(t * sr / baud));
    const step = 2 * Math.PI * (bit ? markHz : spaceHz) / sr;
    while (n < end) {
      out[n++] = Math.sin(phase);
      phase += step;
      if (phase > 2 * Math.PI) phase -= 2 * Math.PI;
    }
  }
  // 5 ms ramps: no clicks at key-up and key-down.
  const r = Math.round(0.005 * sr);
  for (let i = 0; i < r; i++) { const g = i / r; out[i] *= g; out[out.length - 1 - i] *= g; }
  return out;
}
