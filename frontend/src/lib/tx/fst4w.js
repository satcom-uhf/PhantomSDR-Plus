// FST4W transmit (rig station): "CALL GRID4 DBM" -> 50 bits (as WSPR type 1)
// -> CRC-24 -> LDPC(240,74) -> 160 tones (4 sync blocks) -> 4-GFSK, BT = 1,
// h = 1, as WSJT-X genfst4 / gen_fst4wave. Packing, CRC, code and tone map
// are the decoder's own (fst4w.js), so a round trip checks them all.

import { FST4W_PERIODS, fst4wTones, fst4wAddCrc, packWsprType1 } from "../../fst4w.js";
import { gfsk } from "../ftxTx.js";
import { wsprCallOk } from "./wspr.js";

/** Periods the rig station can send in one transmission (the server takes up to 900 s). */
export const FST4W_TX_PERIODS = [120, 300, 900];

export function fst4wSymbols(call, grid, dbm) {
  if (!wsprCallOk(call) || !/^[A-R]{2}[0-9]{2}$/i.test(grid)) return null;
  return fst4wTones(fst4wAddCrc(packWsprType1(String(call).toUpperCase(), grid, Number(dbm))));
}

/** Tones -> Float32 audio; tone 0 at audioHz (the signal spans 4 tone steps). */
export function fst4wAudio(tones, period, audioHz = 1500, sampleRate = 12000) {
  const P = FST4W_PERIODS[period];
  const out = gfsk(Array.from(tones), audioHz, 1.0, P.nsps / 12000, sampleRate);
  for (let i = 0; i < out.length; i++) out[i] *= 0.9;
  return out;
}
