// HF FAX transmit (rig station): a grey picture -> WEFAX audio, the sequence
// fax.js's receiver expects (and ~/sdr-shots/scripts/fax-gen.mjs proves):
//   start tone   5 s, black/white alternating at 300 Hz (IOC 576)
//   phasing     30 s (60 lines) of white lines with a 5 % black pulse at the line start
//   picture     one line per 60/lpm s, 1500 Hz black ... 2300 Hz white
//   stop tone    5 s at 450 Hz, then a short black tail
// One phase-continuous FM tone, as a fax transmitter's subcarrier.

export const FAX_IOC = 576;
export const FAX_WIDTH = Math.round(Math.PI * FAX_IOC); // 1810 pixels per line

/**
 * @param {Uint8Array} gray   width*height, 0 = black ... 255 = white
 * @param {number} width
 * @param {number} height
 * @param {object} o          { lpm=120, sampleRate=12000, startS=5, phasingS=20, stopS=5 }
 */
export function faxAudio(gray, width, height, o = {}) {
  const sr = o.sampleRate || 12000;
  const lpm = o.lpm || 120;
  const spl = sr * 60 / lpm;
  const startS = o.startS ?? 5, phasingS = o.phasingS ?? 30, stopS = o.stopS ?? 5;
  const total = Math.round((startS + phasingS + height * 60 / lpm + stopS + 1) * sr);
  const out = new Float32Array(total);
  let t = 0, ph = 0;
  const put = (lvl) => { ph += 2 * Math.PI * (1500 + 800 * lvl) / sr; if (ph > 2 * Math.PI) ph -= 2 * Math.PI; out[t++] = Math.sin(ph); };
  for (let k = 0; k < startS * sr; k++) put(Math.floor(k * 300 * 2 / sr) % 2);
  for (let k = 0; k < phasingS * sr; k++) put(((k % spl) / spl) < 0.05 ? 0 : 1);
  for (let r = 0; r < height; r++) {
    const row = r * width;
    for (let k = 0; k < spl; k++) put(gray[row + Math.min(width - 1, Math.floor(k / spl * width))] / 255);
  }
  for (let k = 0; k < stopS * sr; k++) put(Math.floor(k * 450 * 2 / sr) % 2);
  while (t < out.length) put(0);
  return out;
}
