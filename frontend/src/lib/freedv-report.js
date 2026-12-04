// freedv-report.js — report this station to FreeDV Reporter (qso.freedv.org)
// =========================================================================
// The reporting side of the protocol, as FreeDV's own client sends it
// (freedv-backend src/reporting/FreeDVReporter.cpp, protocol_version 2):
//   connect auth : { role: "report", callsign, grid_square, version,
//                    rx_only, os, protocol_version: 2 }
//   emits        : freq_change {freq (Hz)}
//                  tx_report {mode, transmitting}      mode "RADEV1"
//                  message_update {message}
// (rx_report {callsign, mode, snr} needs the callsign a station sends in its
// RADE end-of-over data, which the RADE helper does not decode yet: none.)
// Used by the rig station's RADE window, only when the operator switches it on.

import { io } from "socket.io-client";

const REPORTER_URL = "https://qso.freedv.org";

/**
 * @param {{ callsign: string, grid: string, version: string, os?: string,
 *           onStatus?: (s: string) => void }} o
 */
export function startReporting(o) {
  const state = { freq: 0, mode: "RADEV1", tx: false, message: "" };
  const status = (s) => o.onStatus && o.onStatus(s);
  const socket = io(REPORTER_URL, {
    transports: ["websocket"],
    reconnection: true,
    reconnectionDelay: 5000,
    auth: {
      role: "report",
      callsign: String(o.callsign || "").toUpperCase(),
      grid_square: String(o.grid || "").toUpperCase(),
      version: o.version,
      rx_only: false,
      os: o.os || "Linux",
      protocol_version: 2,
    },
  });
  // On every (re)connect the server knows nothing: send the current state.
  socket.on("connect", () => {
    status("Reporting as " + String(o.callsign).toUpperCase());
    if (state.freq) socket.emit("freq_change", { freq: state.freq });
    socket.emit("tx_report", { mode: state.mode, transmitting: state.tx });
    if (state.message) socket.emit("message_update", { message: state.message });
  });
  socket.on("disconnect", () => status("Reporter: disconnected, retrying…"));
  socket.on("connect_error", (e) => status("Reporter: " + (e && e.message ? e.message : "cannot connect")));
  return {
    setFreq(hz) {
      hz = Math.round(Number(hz) || 0);
      if (!hz || hz === state.freq) return;
      state.freq = hz;
      if (socket.connected) socket.emit("freq_change", { freq: hz });
    },
    setTx(on, mode = "RADEV1") {
      if (!!on === state.tx && mode === state.mode) return;
      state.tx = !!on;
      state.mode = mode;
      if (socket.connected) socket.emit("tx_report", { mode, transmitting: state.tx });
    },
    setMessage(m) {
      m = String(m || "").slice(0, 80);
      if (m === state.message) return;
      state.message = m;
      if (socket.connected) socket.emit("message_update", { message: m });
    },
    stop() {
      try { socket.disconnect(); } catch (_) {}
    },
  };
}
