// FT8 / FT4 transmit audio for the rig station (Desktop PhantomSDR+ with the
// transceiver as the receiver): message text -> tones (ft8_lib's own encoder,
// modules/ft4.js encodeFTx) -> a GFSK waveform, the same synthesis as ft8_lib's
// demo/gen_ft8.c synth_gfsk(), which WSJT-X's jt9 decodes at exactly its
// synthesised SNR (checked 2026-09-27 with the offline test generator).

import { encodeFTx } from "../modules/ft4.js";

export const FTX = {
  FT8: { protocol: 0, symbol: 0.160, bt: 2.0, slot: 15.0, tones: 79 },
  FT4: { protocol: 1, symbol: 0.048, bt: 1.0, slot: 7.5, tones: 105 },
};

// Start of a transmission after the slot boundary, as WSJT-X sends it.
export const TX_START_S = 0.5;

function erf(x) {
  const s = Math.sign(x);
  x = Math.abs(x);
  const t = 1 / (1 + 0.3275911 * x);
  const y = 1 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736) * t + 0.254829592) * t * Math.exp(-x * x);
  return s * y;
}

/** synth_gfsk() of ft8_lib demo/gen_ft8.c: tones -> unit-amplitude audio. */
export function gfsk(tones, f0, bt, symbolPeriod, sampleRate) {
  const K = 5.336446; // pi * sqrt(2 / ln 2)
  const n = Math.round(sampleRate * symbolPeriod);
  const nw = tones.length * n;
  const dphiPeak = 2 * Math.PI / n;
  const pulse = new Float64Array(3 * n);
  for (let i = 0; i < 3 * n; i++) {
    const t = i / n - 1.5;
    pulse[i] = (erf(K * bt * (t + 0.5)) - erf(K * bt * (t - 0.5))) / 2;
  }
  const dphi = new Float64Array(nw + 2 * n).fill(2 * Math.PI * f0 / sampleRate);
  for (let i = 0; i < tones.length; i++) {
    for (let j = 0; j < 3 * n; j++) dphi[j + i * n] += dphiPeak * tones[i] * pulse[j];
  }
  for (let j = 0; j < 2 * n; j++) {
    dphi[j] += dphiPeak * pulse[j + n] * tones[0];
    dphi[j + tones.length * n] += dphiPeak * pulse[j] * tones[tones.length - 1];
  }
  const out = new Float32Array(nw);
  let phi = 0;
  for (let k = 0; k < nw; k++) {
    out[k] = Math.sin(phi);
    phi = (phi + dphi[k + n]) % (2 * Math.PI);
  }
  // Raised-cosine ramps of 1/8 symbol at both ends: no key clicks.
  const nr = Math.floor(n / 8);
  for (let i = 0; i < nr; i++) {
    const e = (1 - Math.cos(2 * Math.PI * i / (2 * nr))) / 2;
    out[i] *= e;
    out[nw - 1 - i] *= e;
  }
  return out;
}

/** Text -> { samples, durationMs } at 12 kHz, or null if it cannot be sent. */
export async function ftxAudio(mode, text, audioHz, sampleRate = 12000) {
  const m = FTX[mode];
  if (!m) return null;
  const tones = await encodeFTx(text, m.protocol);
  if (!tones) return null;
  const samples = gfsk(tones, audioHz, m.bt, m.symbol, sampleRate);
  return { samples, durationMs: Math.round(samples.length / sampleRate * 1000), sampleRate };
}

/** "+05" / "-12": an FT8 signal report. */
export function fmtReport(db) {
  const v = Math.max(-30, Math.min(49, Math.round(Number(db) || 0)));
  return (v >= 0 ? "+" : "-") + String(Math.abs(v)).padStart(2, "0");
}
