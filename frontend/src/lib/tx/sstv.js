// SSTV transmit (rig station): an RGBA picture -> SSTV audio with the VIS
// header, phase-continuous (one VCO, so no clicks between tones).
//
// Timings and colour formulas are the ones sstv.js's receiver uses
// (KiwiSSTVDecoder._modes, _yuv2rgb): tone = 1500 + v * 800 / 255 Hz,
// sync 1200 Hz; Robot modes in full-range YCbCr (JPEG/BT.601).
//
//   Martin M1/M2   line: sync, porch, G, sep, B, sep, R, sep
//   Scottie S1/S2/DX  one sync at the start; line: sep, G, sep, B, sync, porch, R
//   Robot 36       line: sync, porch, Y, separator (1500 Hz before R-Y on even
//                  lines, 2300 Hz before B-Y on odd), 1900 Hz porch, chroma;
//                  the chroma averaged over the line pair
//   Robot 72       line: sync, porch, Y, sep 1500 + porch 1900, R-Y,
//                  sep 2300 + porch 1500, B-Y

export const SSTV_TX_MODES = {
  robot36:   { name: "Robot 36",   vis: 8,  w: 320, h: 240 },
  robot72:   { name: "Robot 72",   vis: 12, w: 320, h: 240 },
  martin1:   { name: "Martin M1",  vis: 44, w: 320, h: 256, chan: 146.432 },
  martin2:   { name: "Martin M2",  vis: 40, w: 320, h: 256, chan: 73.216 },
  scottie1:  { name: "Scottie S1", vis: 60, w: 320, h: 256, chan: 138.240 },
  scottie2:  { name: "Scottie S2", vis: 56, w: 320, h: 256, chan: 88.064 },
  scottieDX: { name: "Scottie DX", vis: 76, w: 320, h: 256, chan: 345.6 },
};

const fOf = (v) => 1500 + Math.max(0, Math.min(255, v)) * 800 / 255;

/** A phase-continuous tone writer: tone(hz, ms) appends to the output. */
function vco(sampleRate, totalMs) {
  const out = new Float32Array(Math.ceil(totalMs / 1000 * sampleRate) + sampleRate);
  let phase = 0, n = 0, tMs = 0;
  return {
    tone(hz, ms) {
      tMs += ms;
      const end = Math.min(out.length, Math.round(tMs / 1000 * sampleRate));
      const step = 2 * Math.PI * hz / sampleRate;
      while (n < end) { out[n++] = Math.sin(phase); phase += step; if (phase > 2 * Math.PI) phase -= 2 * Math.PI; }
    },
    /** One channel scan: values (length W) spread over ms. */
    scan(values, ms) {
      const W = values.length;
      for (let x = 0; x < W; x++) this.tone(fOf(values[x]), ms / W);
    },
    // A copy, not a view: callers post .buffer, which must hold only the audio.
    done() { return out.slice(0, n); },
  };
}

function visHeader(v, code) {
  v.tone(1900, 300); v.tone(1200, 10); v.tone(1900, 300);
  v.tone(1200, 30); // start bit
  let ones = 0;
  for (let b = 0; b < 7; b++) { const bit = (code >> b) & 1; ones += bit; v.tone(bit ? 1100 : 1300, 30); }
  v.tone(ones % 2 ? 1100 : 1300, 30); // even parity
  v.tone(1200, 30); // stop bit
}

/**
 * @param {Uint8ClampedArray} rgba  w*h*4, already scaled to the mode's size
 * @param {string} modeKey          a key of SSTV_TX_MODES
 * @returns {Float32Array}
 */
export function sstvAudio(rgba, modeKey, sampleRate = 12000) {
  const m = SSTV_TX_MODES[modeKey];
  if (!m) throw new Error("Unknown SSTV mode " + modeKey);
  const { w, h } = m;
  const px = (x, y, c) => rgba[(y * w + x) * 4 + c];
  const row = (y, fn) => { const a = new Float32Array(w); for (let x = 0; x < w; x++) a[x] = fn(x, y); return a; };
  const Y = (x, y) => 0.299 * px(x, y, 0) + 0.587 * px(x, y, 1) + 0.114 * px(x, y, 2);
  const Cb = (x, y) => 128 - 0.168736 * px(x, y, 0) - 0.331264 * px(x, y, 1) + 0.5 * px(x, y, 2);
  const Cr = (x, y) => 128 + 0.5 * px(x, y, 0) - 0.418688 * px(x, y, 1) - 0.081312 * px(x, y, 2);

  const v = vco(sampleRate, 700 + h * 1100);
  visHeader(v, m.vis);

  if (modeKey === "robot36") {
    for (let y = 0; y < h; y++) {
      v.tone(1200, 9); v.tone(1500, 3);
      v.scan(row(y, Y), 88);
      const even = y % 2 === 0;
      const y2 = even ? Math.min(h - 1, y + 1) : y - 1;
      const C = row(y, (x) => ((even ? Cr : Cb)(x, y) + (even ? Cr : Cb)(x, y2)) / 2);
      v.tone(even ? 1500 : 2300, 4.5); v.tone(1900, 1.5);
      v.scan(C, 44);
    }
  } else if (modeKey === "robot72") {
    for (let y = 0; y < h; y++) {
      v.tone(1200, 9); v.tone(1500, 3);
      v.scan(row(y, Y), 138);
      v.tone(1500, 4.5); v.tone(1900, 1.5); v.scan(row(y, Cr), 69);
      v.tone(2300, 4.5); v.tone(1500, 1.5); v.scan(row(y, Cb), 69);
    }
  } else if (modeKey.startsWith("martin")) {
    for (let y = 0; y < h; y++) {
      v.tone(1200, 4.862); v.tone(1500, 0.572);
      v.scan(row(y, (x) => px(x, y, 1)), m.chan); v.tone(1500, 0.572);
      v.scan(row(y, (x) => px(x, y, 2)), m.chan); v.tone(1500, 0.572);
      v.scan(row(y, (x) => px(x, y, 0)), m.chan); v.tone(1500, 0.572);
    }
  } else { // scottie
    v.tone(1200, 9);
    for (let y = 0; y < h; y++) {
      v.tone(1500, 1.5); v.scan(row(y, (x) => px(x, y, 1)), m.chan);
      v.tone(1500, 1.5); v.scan(row(y, (x) => px(x, y, 2)), m.chan);
      v.tone(1200, 9); v.tone(1500, 1.5);
      v.scan(row(y, (x) => px(x, y, 0)), m.chan);
    }
  }
  v.tone(1500, 200); // short tail
  return v.done();
}
