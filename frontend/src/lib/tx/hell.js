// Hellschreiber transmit (rig station): text -> font columns -> keyed audio.
//
// The inverse of hell.js (fldigi feld.cxx receive side): every character is
// scanned column by column, bottom to top, 14 pixels a column, at the mode's
// column rate. On-off modes key the carrier (ink = carrier on); the FSK modes
// shift between two tones, ink on the LOWER tone, as fldigi sends them.
//
// The font is a plain 5 x 7, each row sent as two pixels (14 a column), with
// two blank columns after each character; edges are shaped with a raised
// cosine (fldigi's 4 ms "slow" pulse, shortened for the fast modes) so the
// signal stays narrow.

import { HELL_MODES } from "../../hell.js";

const ROWS = 7, COLS = 5, GAP = 2, TX_COLUMN_LEN = 14;

// 5 x 7 font, rows top to bottom, 5 bits each (MSB = left column).
const F = {
  " ": [0, 0, 0, 0, 0, 0, 0],
  A: ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
  B: ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
  C: ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
  D: ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
  E: ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
  F: ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
  G: ["01110", "10001", "10000", "10111", "10001", "10001", "01111"],
  H: ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
  I: ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
  J: ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
  K: ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
  L: ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
  M: ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
  N: ["10001", "10001", "11001", "10101", "10011", "10001", "10001"],
  O: ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
  P: ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
  Q: ["01110", "10001", "10001", "10001", "10101", "10010", "01101"],
  R: ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
  S: ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
  T: ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
  U: ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
  V: ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
  W: ["10001", "10001", "10001", "10101", "10101", "10101", "01010"],
  X: ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
  Y: ["10001", "10001", "10001", "01010", "00100", "00100", "00100"],
  Z: ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
  0: ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
  1: ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
  2: ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
  3: ["11111", "00010", "00100", "00010", "00001", "10001", "01110"],
  4: ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
  5: ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
  6: ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
  7: ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
  8: ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
  9: ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
  ".": ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
  ",": ["00000", "00000", "00000", "00000", "01100", "00100", "01000"],
  "?": ["01110", "10001", "00001", "00010", "00100", "00000", "00100"],
  "/": ["00000", "00001", "00010", "00100", "01000", "10000", "00000"],
  "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
  "+": ["00000", "00100", "00100", "11111", "00100", "00100", "00000"],
  "=": ["00000", "00000", "11111", "00000", "11111", "00000", "00000"],
  "!": ["00100", "00100", "00100", "00100", "00100", "00000", "00100"],
  ":": ["00000", "01100", "01100", "00000", "01100", "01100", "00000"],
  "'": ["01100", "00100", "01000", "00000", "00000", "00000", "00000"],
  "(": ["00010", "00100", "01000", "01000", "01000", "00100", "00010"],
  ")": ["01000", "00100", "00010", "00010", "00010", "00100", "01000"],
  "@": ["01110", "10001", "00001", "01101", "10101", "10101", "01110"],
  "#": ["01010", "01010", "11111", "01010", "11111", "01010", "01010"],
  "\"": ["01010", "01010", "01010", "00000", "00000", "00000", "00000"],
  "*": ["00000", "00100", "10101", "01110", "10101", "00100", "00000"],
};

/** Text -> columns, each an array of 14 ink bits, pixel 0 at the BOTTOM. */
export function hellColumns(text) {
  const cols = [];
  const blank = () => new Array(TX_COLUMN_LEN).fill(0);
  for (const raw of String(text).toUpperCase().replace(/\s+/g, " ")) {
    const g = F[raw];
    if (!g) continue;
    for (let c = 0; c < COLS; c++) {
      const col = blank();
      for (let r = 0; r < ROWS; r++) {
        const row = g[r];
        const on = row !== 0 && row[c] === "1";
        // Row r (0 = top) -> pixels from the bottom: (ROWS-1-r)*2 and +1.
        const p = (ROWS - 1 - r) * 2;
        col[p] = col[p + 1] = on ? 1 : 0;
      }
      cols.push(col);
    }
    for (let k = 0; k < GAP; k++) cols.push(blank());
  }
  return cols;
}

/**
 * Text -> Float32 audio.
 * @param {object} o { mode='feld', centerHz=1000, sampleRate=12000 }
 */
export function hellAudio(text, o = {}) {
  const m = HELL_MODES.find((x) => x.key === o.mode) || HELL_MODES[0];
  const sr = o.sampleRate || 12000;
  const fc = Number(o.centerHz) || 1000;
  // Half a character of paper either side, so the first and last are whole.
  const cols = [...hellColumns("  "), ...hellColumns(text), ...hellColumns("  ")];
  const pixRate = TX_COLUMN_LEN * m.colrate;
  const nPix = cols.length * TX_COLUMN_LEN;
  const n = Math.round(nPix * sr / pixRate);
  // Keying, one value per sample (pixel boundaries kept exact on average).
  const key = new Float32Array(n);
  let k = 0;
  for (let c = 0; c < cols.length; c++) {
    for (let p = 0; p < TX_COLUMN_LEN; p++) {
      const end = Math.round((c * TX_COLUMN_LEN + p + 1) * sr / pixRate);
      const v = cols[c][p];
      while (k < end && k < n) key[k++] = v;
    }
  }
  // Raised-cosine edges: a Hann smoothing of the keying, 4 ms or half a pixel.
  const rise = Math.max(1, Math.round(Math.min(0.004, 0.5 / pixRate) * sr));
  const h = new Float32Array(rise);
  let hs = 0;
  for (let i = 0; i < rise; i++) { h[i] = 0.5 - 0.5 * Math.cos(2 * Math.PI * (i + 0.5) / rise); hs += h[i]; }
  for (let i = 0; i < rise; i++) h[i] /= hs;
  const env = new Float32Array(n);
  const half = rise >> 1;
  for (let i = 0; i < n; i++) {
    let s = 0;
    for (let j = 0; j < rise; j++) { const q = i + j - half; if (q >= 0 && q < n) s += key[q] * h[j]; }
    env[i] = s;
  }
  const out = new Float32Array(n);
  let ph = 0;
  if (m.fsk) {
    // Ink = lower tone, paper = upper; the smoothed keying steers the
    // frequency, so the phase stays continuous.
    for (let i = 0; i < n; i++) {
      const f = fc + m.shift / 2 - env[i] * m.shift;
      ph += 2 * Math.PI * f / sr;
      if (ph > 2 * Math.PI) ph -= 2 * Math.PI;
      out[i] = 0.9 * Math.sin(ph);
    }
    const r = Math.round(0.005 * sr);
    for (let i = 0; i < r && i < n; i++) { out[i] *= i / r; out[n - 1 - i] *= i / r; }
  } else {
    const w = 2 * Math.PI * fc / sr;
    for (let i = 0; i < n; i++) { out[i] = 0.9 * env[i] * Math.sin(ph); ph += w; if (ph > 2 * Math.PI) ph -= 2 * Math.PI; }
  }
  return out;
}
