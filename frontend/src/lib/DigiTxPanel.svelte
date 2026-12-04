<script>
  // Text-mode transmit for the rig station (Desktop PhantomSDR+ with the
  // transceiver as the receiver), in the FLDIGI window: RTTY and PSK now,
  // MFSK, Olivia/Contestia, DominoEX/THOR, Hell, THROB, MT63 and Packet/APRS
  // (unconnected UI frames) - lib/tx/*.js.
  //
  // It sends on the frequency the decoder listens to (the FLDIGI centre), in
  // the mode the window is set to, like fldigi. The audio is built in the page
  // and handed to the local rig server, which keys PTT around it; PTT safety
  // (timeout, heartbeat, page closing) is the server's.
  import { rttyAudio } from "./tx/rtty.js";
  import { pskAudio } from "./tx/psk.js";
  import { mfskAudio, oliviaAudio, ifkAudio } from "./tx/fldigiModes.js";
  import { hellAudio } from "./tx/hell.js";
  import { throbAudio } from "./tx/throb.js";
  import { mt63Audio } from "./tx/mt63.js";
  import { aleAudio, aleSounding, aleCall, aleAddress } from "./tx/ale.js";
  import { MT63_MODES } from "../mt63.js";
  import { uiFrame, packetAudio, aprsPosition, aprsMessage, aprsStatus, parseCall, APRS_TOCALL } from "./tx/packet.js";
  import { HELL_MODES } from "../hell.js";
  import { THROB_MODES } from "../throb.js";
  import { onMount, onDestroy } from "svelte";
  import WsprTxPanel from "./WsprTxPanel.svelte";
  import Msk144TxPanel from "./Msk144TxPanel.svelte";
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";

  /** () => the FLDIGI window's effective config (App.svelte _fskEffectiveConfig). */
  export let getCfg = () => ({});
  export let variant = "ham";
  export let pskMode = "bpsk31";

  const LS = "rigDigiTx.";
  const load = (k, d) => { try { const v = localStorage.getItem(LS + k); return v === null ? d : JSON.parse(v); } catch (_) { return d; } };
  const save = (k, v) => { try { localStorage.setItem(LS + k, JSON.stringify(v)); } catch (_) {} };

  // From Rig → Operator details.
  $: myCall = $operator.call;
  $: myName = $operator.name.toUpperCase();
  $: myQth = $operator.qth.toUpperCase();
  let dxCall = "";

  // Packet / APRS: our SSID, the destination of plain packet text, the
  // digipeater path, and the APRS beacon comment.
  let ssid = load("ssid", 0);
  let pktTo = load("pktTo", "CQ");
  let path = load("path", "WIDE1-1,WIDE2-1");
  let comment = load("comment", "PhantomSDR+ rig station");
  let msgId = load("msgId", 1);
  $: save("ssid", ssid); $: save("pktTo", pktTo); $: save("path", path); $: save("comment", comment);
  $: isPacket = variant === "packet" || variant === "aprs";
  $: isAle = variant === "ale";
  // ALE: how long the call is repeated so scanning stations stop on it.
  let scanS = load("aleScan", 5);
  $: save("aleScan", scanS);

  // A new mode in the window retunes the rig (Packet 1200 = FM): never let a
  // transmission run on into it, and do not show the last mode's status.
  let shownVariant = variant;
  $: if (variant !== shownVariant) {
    shownVariant = variant;
    if (transmitting) abort().then(() => (status = "Aborted: the mode changed"));
    else status = "";
  }
  $: src = myCall ? (Number(ssid) ? `${myCall}-${Number(ssid)}` : myCall) : "";

  let text = "";
  let status = "";
  let transmitting = false;
  let endTimer = null;

  // The window's settings change without this panel hearing of it (the
  // Olivia / MFSK sub-mode pickers): re-read them now and then for the label.
  let cfgTick = 0;
  let tickTimer = null;
  onMount(() => { tickTimer = setInterval(() => cfgTick++, 1000); return useOperator(); });
  onDestroy(() => clearInterval(tickTimer));

  // What each mode needs to transmit; null = no transmitter for it yet.
  $: txMode = modeLabel(variant, pskMode, cfgTick);
  function modeLabel(v, pm) {
    const cfg = (getCfg && getCfg()) || {};
    if (v === "ham") return "RTTY";
    if (v === "psk31") return pm === "browser" ? "BPSK31" : String(pm).toUpperCase();
    if (v === "olivia") return `${cfg.contestia ? "CONTESTIA" : "OLIVIA"} ${cfg.tones}/${cfg.bandwidth}`;
    if (v === "mfsk" || v === "dominoex" || v === "thor") return String(cfg.modemMode || v).toUpperCase();
    if (v === "hell") return (HELL_MODES.find((m) => m.key === cfg.modemMode) || HELL_MODES[0]).label.toUpperCase();
    if (v === "mt63") return (MT63_MODES.find((m) => m.key === cfg.modemMode) || MT63_MODES[3]).label.toUpperCase();
    if (v === "throb") return (THROB_MODES.find((m) => m.key === cfg.modemMode) || THROB_MODES[1]).label;
    if (v === "ale") return "ALE 2G";
    if (v === "packet" || v === "aprs") return `${v === "aprs" ? "APRS" : "PACKET"} ${cfg.baud === 300 ? 300 : 1200} Bd`;
    return null;
  }

  const MACROS = [
    { label: "CQ", text: () => `CQ CQ CQ DE ${myCall} ${myCall} ${myCall} PSE K` },
    { label: "ANS", text: () => `${dxCall || "?"} DE ${myCall} ${myCall} K` },
    { label: "QSO", text: () => `${dxCall || "?"} DE ${myCall} - TNX FER CALL - UR RST 599 599 -${myName ? " NAME " + myName + " " + myName : ""}${myQth ? " - QTH " + myQth + " " + myQth : ""} - HW? ${dxCall || "?"} DE ${myCall} K` },
    { label: "73", text: () => `${dxCall || "?"} DE ${myCall} - TNX FER QSO - 73 ES GL - ${dxCall || "?"} DE ${myCall} SK` },
  ];

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  function audioFor(msg) {
    const cfg = getCfg() || {};
    const center = Number(cfg.center) || 1000;
    // Each transmission starts and ends on a fresh line at the far end.
    const body = `\n${msg}\n`;
    if (txMode === "RTTY") {
      return rttyAudio(body, { centerHz: center, shiftHz: Number(cfg.shift) || 170, baud: Number(cfg.baud) || 45.45, inverted: !!cfg.inverted });
    }
    if (variant === "psk31") {
      return pskAudio(body, { mode: pskMode === "browser" ? "bpsk31" : pskMode, centerHz: center });
    }
    if (variant === "mfsk") return mfskAudio(body, { mode: cfg.modemMode, centerHz: center });
    if (variant === "olivia") {
      return oliviaAudio(body, { tones: Number(cfg.tones) || 8, bandwidth: Number(cfg.bandwidth) || 250, contestia: !!cfg.contestia, centerHz: center });
    }
    if (variant === "dominoex" || variant === "thor") {
      return ifkAudio(body, { family: variant, mode: cfg.modemMode, centerHz: center });
    }
    if (variant === "hell") return hellAudio(msg, { mode: cfg.modemMode, centerHz: center });
    if (variant === "mt63") return mt63Audio(body, { mode: cfg.modemMode, centerHz: center });
    if (variant === "throb") return throbAudio(body, { mode: cfg.modemMode, centerHz: center });
    if (isPacket) return packetFor(variant === "aprs" ? aprsStatus(msg) : msg, variant === "aprs" ? APRS_TOCALL : pktTo);
    return null;
  }

  /** One UI frame from us, on the window's speed (1200 FM / 300 HF). */
  function packetFor(info, dst) {
    const cfg = getCfg() || {};
    const digis = String(path || "").toUpperCase().split(/[\s,]+/).filter(Boolean);
    if (digis.some((d) => !parseCall(d))) { status = `Bad path: ${path}`; return null; }
    if (!parseCall(dst)) { status = `Bad destination: ${dst}`; return null; }
    const f = uiFrame({ src, dst: String(dst).toUpperCase(), path: digis, info: info.replace(/\n/g, " ").trim() });
    if (!f) { status = "Callsign cannot be sent in AX.25 (max 6 characters)"; return null; }
    return packetAudio([f], { baud: cfg.baud, centerHz: Number(cfg.center) || 1700 });
  }

  // ALE: a sounding ("this is", accepting calls) or a call to His call, with
  // the text box as an AMD message. The address is the callsign.
  function sendAleSound() {
    const w = aleSounding(myCall, { seconds: Math.max(2, Number(scanS) || 5), tis: true });
    if (!w) { status = "Callsign cannot be an ALE address"; return; }
    transmitRaw(aleAudio(w), "ALE sounding");
  }
  function sendAleCall() {
    if (!aleAddress(dxCall)) { status = "Type His call (the station's ALE address)"; return; }
    const w = aleCall(dxCall, myCall, { scanSeconds: Number(scanS) || 0, amd: text.trim() });
    if (!w) { status = "Callsign cannot be an ALE address"; return; }
    transmitRaw(aleAudio(w), `ALE call to ${dxCall}${text.trim() ? " + AMD" : ""}`).then(() => { if (transmitting) text = ""; });
  }

  // APRS buttons: position from the locator, message to "His call".
  function sendBeacon() {
    const info = aprsPosition($operator.grid, comment ? " " + comment : "");
    if (!info) { status = "Set your locator first: Rig → Operator details"; return; }
    transmitRaw(packetFor(info, APRS_TOCALL), "APRS position");
  }
  function sendAprsMsg() {
    const t = text.trim();
    if (!t || !dxCall) { status = "Type the message and His call"; return; }
    const id = String(msgId);
    msgId = (msgId % 999) + 1; save("msgId", msgId);
    transmitRaw(packetFor(aprsMessage(dxCall, t, id), APRS_TOCALL), `APRS message to ${dxCall}`)
      .then(() => { if (transmitting) text = ""; });
  }

  async function transmit(msg) {
    msg = String(msg || "").trim();
    if (!msg || transmitting) return;
    if (!txMode) { status = "No transmitter for this mode yet"; return; }
    if (!myCall) { status = NO_CALL; return; }
    return transmitRaw(audioFor(msg), txMode);
  }

  async function transmitRaw(samples, what) {
    if (transmitting) return;
    if (!myCall) { status = NO_CALL; return; }
    if (!samples) return;
    if (samples.length > 12000 * 600) { status = "Too long for one transmission (max 10 min)"; return; }
    await post("dataMode", 1); // the rig in USB-D: audio from the USB codec
    const at = Date.now() + 300;
    const r = await fetch(`/rig/txplay?rate=12000&at=${at}`, {
      method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: samples.buffer,
    }).then((x) => x.json()).catch(() => ({}));
    if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; return; }
    transmitting = true;
    const secs = Math.round(r.durMs / 1000);
    status = `TX ${what}: ${secs} s`;
    clearTimeout(endTimer);
    endTimer = setTimeout(() => { transmitting = false; status = `Sent (${what}, ${secs} s)`; }, r.durMs + 400);
  }

  async function abort() {
    clearTimeout(endTimer);
    await post("txHalt", 1);
    transmitting = false;
    status = "Aborted";
  }

  function sendText() {
    const t = text;
    transmit(t).then(() => { if (transmitting) text = ""; });
  }
</script>

{#if variant === "fst4w"}
  <WsprTxPanel mode="fst4w" period={cfgTick >= 0 ? (getCfg() || {}).period : 120} />
{:else if variant === "msk144"}
  <Msk144TxPanel {getCfg} />
{:else}
<div class="digitx">
  <div class="row">
    <span class="lab">TX {txMode || "—"}</span>
    <span class="lab">My call</span>
    <span class="val" title="Rig → Operator details">{myCall || "—"}</span>
    <span class="lab">His call</span>
    <input class="in" bind:value={dxCall} on:input={() => (dxCall = dxCall.toUpperCase())} on:keydown|stopPropagation />
    <span class="lab" title="Name and QTH: Rig → Operator details">{myName ? "Name " + myName : ""}{myQth ? " · QTH " + myQth : ""}</span>
  </div>
  {#if isAle}
  <div class="row">
    <span class="lab">Scan</span>
    <select class="in short" bind:value={scanS}>{#each [0, 2, 5, 10, 20, 30] as v}<option value={v}>{v} s</option>{/each}</select>
    <button class="b" disabled={transmitting} on:click={sendAleSound} title="Sounding: TIS your call (accepting calls)">Sound</button>
    <button class="b" disabled={transmitting} on:click={sendAleCall} title="Call His call; the text below goes as an AMD message">Call</button>
  </div>
  {/if}
  {#if isPacket}
  <div class="row">
    <span class="lab">SSID</span>
    <select class="in short" bind:value={ssid}>{#each Array(16) as _, i}<option value={i}>{i ? "-" + i : "none"}</option>{/each}</select>
    {#if variant === "packet"}
      <span class="lab">To</span>
      <input class="in" bind:value={pktTo} on:input={() => (pktTo = pktTo.toUpperCase())} on:keydown|stopPropagation />
    {/if}
    <span class="lab">Path</span>
    <input class="in mid" bind:value={path} on:input={() => (path = path.toUpperCase())} on:keydown|stopPropagation placeholder="none" title="Digipeaters, comma separated (empty = direct)" />
    {#if variant === "aprs"}
      <span class="lab">Comment</span>
      <input class="in mid" bind:value={comment} on:keydown|stopPropagation />
      <button class="b" disabled={transmitting} on:click={sendBeacon} title="Position from your locator: Rig → Operator details">Beacon</button>
      <button class="b" disabled={transmitting} on:click={sendAprsMsg} title="The text below, as an APRS message to His call">Message</button>
    {/if}
    {#if cfgTick >= 0 && (getCfg() || {}).baud !== 300}<span class="lab warn">1200 Bd: rig in FM</span>{/if}
  </div>
  {/if}
  <div class="row">
    {#each (isPacket || isAle ? [] : MACROS) as m}
      <button class="b" disabled={transmitting || !txMode} on:click={() => transmit(m.text())} title={m.text()}>{m.label}</button>
    {/each}
    {#if !isAle}<button class="b tx" class:on={transmitting} disabled={transmitting || !txMode || !text.trim()} on:click={sendText}>TX text</button>{/if}
    <button class="b" on:click={abort}>Abort</button>
    <span class="status" class:txing={transmitting}>{status}</span>
  </div>
  <textarea class="area" rows="3" placeholder={!txMode ? "No transmitter for this mode yet" : isAle ? "AMD message for Call (optional, max 90 characters)" : variant === "aprs" ? "Type here: TX text = APRS status, Message = to His call" : `Type here, then TX text (${txMode} on the decoder's frequency)`}
    bind:value={text} on:keydown|stopPropagation></textarea>
</div>
{/if}

<style>
  .digitx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .in.short { width: 64px; }
  .in.mid { width: 140px; }
  .warn { color: #ffd27a; }
  .in { width: 84px; padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); }
  .b:disabled { opacity: 0.45; }
  .b.tx.on { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .status { color: #a3eced; }
  .val { color: #e6f0ff; font-family: ui-monospace, monospace; min-width: 48px; }
  .status.txing { color: #ffb4a8; font-weight: 700; }
  .area { width: 100%; padding: 6px; border-radius: 4px; font-family: ui-monospace, monospace; font-size: 13px;
    color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; resize: vertical; }
</style>
