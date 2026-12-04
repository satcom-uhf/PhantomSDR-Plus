// Packet (AX.25 UI frames) and APRS transmit (rig station), the inverse of
// ax25.js: frame -> FCS -> HDLC (flags, bit stuffing) -> NRZI -> AFSK.
//
//   1200 Bd Bell 202: 1200 / 2200 Hz, for FM (10 m / 6 m / VHF).
//   300 Bd HF: two tones 200 Hz apart around the FLDIGI centre, in USB.
//
// Only unconnected (UI) frames: beacons, unproto text and APRS. Connected
// mode needs an AX.25 link layer with retries, which a monitor does not.

import { crc16x25 } from "../../ax25.js";

// ── Frame ─────────────────────────────────────────────────────────────────
export function parseCall(name) {
  const m = String(name || "").toUpperCase().trim().match(/^([A-Z0-9]{1,6})(?:-(\d{1,2}))?$/);
  if (!m) return null;
  const ssid = m[2] ? Number(m[2]) : 0;
  return ssid <= 15 ? { call: m[1], ssid } : null;
}

function addrBytes(name, last, hbit) {
  const a = parseCall(name);
  if (!a) return null;
  const out = [];
  for (let i = 0; i < 6; i++) out.push((a.call.charCodeAt(i) || 0x20) << 1);
  out.push(0x60 | (a.ssid << 1) | (last ? 1 : 0) | (hbit ? 0x80 : 0));
  return out;
}

/**
 * A UI frame (with FCS) as bytes, or null if a callsign is not valid.
 * The path is a list of digipeaters ("WIDE1-1", "WIDE2-1", ...).
 */
export function uiFrame({ src, dst, path = [], info = "", pid = 0xf0 }) {
  const parts = [addrBytes(dst, false, true), addrBytes(src, path.length === 0, false)];
  path.forEach((d, i) => parts.push(addrBytes(d, i === path.length - 1, false)));
  if (parts.some((p) => !p)) return null;
  const b = parts.flat();
  b.push(0x03, pid);
  for (const ch of new TextEncoder().encode(info)) b.push(ch);
  const fcs = crc16x25(Uint8Array.from(b));
  b.push(fcs & 0xff, fcs >> 8);
  return Uint8Array.from(b);
}

// ── HDLC + NRZI + AFSK ────────────────────────────────────────────────────
/** Frames -> line bits (after stuffing, before NRZI). */
export function hdlcBits(frames, preambleFlags, tailFlags = 3) {
  const bits = [];
  const flag = () => { for (let i = 0; i < 8; i++) bits.push((0x7e >> i) & 1); };
  for (let i = 0; i < preambleFlags; i++) flag();
  for (const f of frames) {
    let ones = 0;
    for (const byte of f) {
      for (let i = 0; i < 8; i++) {
        const bit = (byte >> i) & 1;
        bits.push(bit);
        if (bit) { if (++ones === 5) { bits.push(0); ones = 0; } } else ones = 0;
      }
    }
    flag(); // closes this frame, opens the next
  }
  for (let i = 0; i < tailFlags; i++) flag();
  return bits;
}

/**
 * Frames -> Float32 audio.
 * @param {Uint8Array[]} frames
 * @param {object} o { baud=1200|300, centerHz (300 Bd), sampleRate=12000, txDelayMs }
 */
export function packetAudio(frames, o = {}) {
  const baud = Number(o.baud) === 300 ? 300 : 1200;
  const sr = o.sampleRate || 12000;
  const c = Number(o.centerHz) || 1700;
  const [mark, space] = baud === 1200 ? [1200, 2200] : [c - 100, c + 100];
  // TXDELAY: flags before the frame, so the far receiver's clock settles.
  const delayMs = Number(o.txDelayMs) || (baud === 1200 ? 300 : 500);
  const pre = Math.max(8, Math.ceil(delayMs / 1000 * baud / 8));
  const bits = hdlcBits(frames, pre);
  const n = Math.round(bits.length * sr / baud);
  const out = new Float32Array(n);
  let tone = mark, ph = 0, k = 0;
  for (let i = 0; i < bits.length; i++) {
    if (bits[i] === 0) tone = tone === mark ? space : mark; // NRZI: 0 = change
    const end = Math.round((i + 1) * sr / baud);
    const w = 2 * Math.PI * tone / sr;
    while (k < end) { out[k++] = 0.9 * Math.sin(ph); ph += w; if (ph > 2 * Math.PI) ph -= 2 * Math.PI; }
  }
  const r = Math.round(0.003 * sr);
  for (let i = 0; i < r && i < n; i++) { out[i] *= i / r; out[n - 1 - i] *= i / r; }
  return out;
}

// ── APRS ──────────────────────────────────────────────────────────────────
// Experimental-software destination (APZxxx) as the APRS spec allows.
export const APRS_TOCALL = "APZPSD";

/** Maidenhead (4/6) -> centre of the square, { lat, lon }. */
export function gridToLatLon(grid) {
  const g = String(grid || "").toUpperCase();
  if (!/^[A-R]{2}[0-9]{2}([A-X]{2})?$/.test(g)) return null;
  let lon = (g.charCodeAt(0) - 65) * 20 - 180 + Number(g[2]) * 2;
  let lat = (g.charCodeAt(1) - 65) * 10 - 90 + Number(g[3]);
  if (g.length === 6) {
    lon += (g.charCodeAt(4) - 65) * (2 / 24) + 1 / 24;
    lat += (g.charCodeAt(5) - 65) * (1 / 24) + 1 / 48;
  } else { lon += 1; lat += 0.5; }
  return { lat, lon };
}

function dm(v, degDigits, pos, neg) {
  const a = Math.abs(v);
  let d = Math.floor(a);
  let m = Math.round((a - d) * 60 * 100) / 100;
  if (m >= 60) { d += 1; m = 0; }
  return String(d).padStart(degDigits, "0") + m.toFixed(2).padStart(5, "0") + (v >= 0 ? pos : neg);
}

/** Position without timestamp, no messaging: "!DDMM.mmN/DDDMM.mmE-comment". */
export function aprsPosition(grid, comment = "", symbol = "/-") {
  const p = gridToLatLon(grid);
  if (!p) return null;
  return `!${dm(p.lat, 2, "N", "S")}${symbol[0]}${dm(p.lon, 3, "E", "W")}${symbol[1]}${comment}`.slice(0, 256);
}

/** Message to a station: ":ADDRESSEE:text{id". */
export function aprsMessage(to, text, id) {
  const a = String(to || "").toUpperCase().trim().slice(0, 9).padEnd(9, " ");
  const t = String(text).replace(/[|~{]/g, "").slice(0, 67);
  return `:${a}:${t}${id ? "{" + id : ""}`;
}

export const aprsStatus = (text) => `>${String(text).slice(0, 62)}`;
