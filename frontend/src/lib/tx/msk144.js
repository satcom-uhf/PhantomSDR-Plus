// MSK144 transmit (rig station): a standard WSJT-X message -> 77 bits
// (lib/pack77.js) -> CRC-13 + LDPC(128,90) + two sync words -> 144 MSK bits
// -> one 72 ms frame, repeated for the whole transmission, as WSJT-X sends
// it (genmsk_128_90). Tones 1000 / 2000 Hz around a 1500 Hz centre.
//
// Messages: "CQ CALL GRID", "DX CALL GRID", "DX CALL +NN", "DX CALL R+NN",
// "DX CALL RRR", "DX CALL RR73", "DX CALL 73". The 40-bit short (Sh)
// messages are not sent (the receiver does not decode them either).

import { pack77std } from "../pack77.js";
import { msk144Tones, msk144Wave } from "../../msk144.js";

const FRAME_S = 0.072;

/** "A B [C]" -> 77 bits, or null. */
export function msk144Bits(text) {
  const w = String(text).trim().toUpperCase().split(/\s+/);
  if (w.length < 2 || w.length > 3) return null;
  try { return pack77std(w[0], w[1], w[2] || ""); } catch (_) { return null; }
}

/**
 * Message -> Float32 audio of `seconds` (whole frames).
 * @param {object} o { centerHz=1500, seconds, sampleRate=12000 }
 */
export function msk144Audio(text, o = {}) {
  const bits = msk144Bits(text);
  if (!bits) return null;
  const nframes = Math.max(1, Math.floor((Number(o.seconds) || 14) / FRAME_S));
  const out = msk144Wave(msk144Tones(bits), nframes, Number(o.centerHz) || 1500);
  const r = 60; // 5 ms ramps
  for (let i = 0; i < r; i++) { out[i] *= 0.9 * i / r; out[out.length - 1 - i] *= 0.9 * i / r; }
  for (let i = r; i < out.length - r; i++) out[i] *= 0.9;
  return out;
}
