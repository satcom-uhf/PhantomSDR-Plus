<script>
  // FT8 / FT4 transmit for the rig station (Desktop PhantomSDR+ with the
  // transceiver as the receiver), in the FT8/FT4 decoder window.
  //
  // Like WSJT-X: six standard messages (Tx1-Tx6), double-click a decode to
  // call that station, auto-sequencing on the replies addressed to us. The
  // page builds the audio (lib/ftxTx.js) and hands it to the local rig server
  // with its start time; the server keys PTT around it. PTT safety (timeout,
  // heartbeat, page closing) is the server's.
  import { onMount, onDestroy } from "svelte";
  import { FTX, TX_START_S, ftxAudio, fmtReport } from "./ftxTx.js";
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";

  export let mode = "FT8"; // "FT8" | "FT4"

  const LS = "rigFtxTx.";
  const load = (k, d) => { try { const v = localStorage.getItem(LS + k); return v === null ? d : JSON.parse(v); } catch (_) { return d; } };
  const save = (k, v) => { try { localStorage.setItem(LS + k, JSON.stringify(v)); } catch (_) {} };

  // From Rig → Operator details (FT8 sends a 4-character locator).
  $: myCall = $operator.call;
  $: myGrid = $operator.grid.slice(0, 4);
  let txHz = load("txHz", 1500);
  let autoSeq = load("autoSeq", true);
  $: save("txHz", txHz); $: save("autoSeq", autoSeq);

  let enabled = false;      // Enable TX
  let txEven = true;        // transmit in the 1st (even) slots
  let dxCall = "";
  let dxGrid = "";
  let rptSent = -10;        // our report of the DX's signal
  let rptRcvd = null;       // their report of ours
  let cur = 6;              // the message being sent, 1..6
  let repeats = 0;          // times the current message has gone out
  let status = "";
  let log = load("log", []);
  let transmitting = false;

  $: P = (FTX[mode] || FTX.FT8).slot;
  $: rpt = fmtReport(rptSent);
  // Built on demand (not only reactively): onDecodes() must see a change at
  // once, before Svelte has re-run the reactive block.
  function msgText(k) {
    const r = fmtReport(rptSent);
    switch (k) {
      case 1: return dxCall ? `${dxCall} ${myCall} ${myGrid}` : "";
      case 2: return dxCall ? `${dxCall} ${myCall} ${r}` : "";
      case 3: return dxCall ? `${dxCall} ${myCall} R${r}` : "";
      case 4: return dxCall ? `${dxCall} ${myCall} RR73` : "";
      case 5: return dxCall ? `${dxCall} ${myCall} 73` : "";
      default: return `CQ ${myCall} ${myGrid}`;
    }
  }
  $: msgs = (dxCall, myCall, myGrid, rptSent, { 1: msgText(1), 2: msgText(2), 3: msgText(3), 4: msgText(4), 5: msgText(5), 6: msgText(6) });

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  // ── Slots ──────────────────────────────────────────────────────────────
  const slotIdx = (tSec) => Math.floor(tSec / P);
  const isOurs = (idx) => (idx % 2 === 0) === txEven;

  // ── Choosing whom to call (double-click on a decode) ────────────────────
  function words(text) { return String(text || "").trim().toUpperCase().split(/\s+/); }
  const isGrid = (w) => /^[A-R]{2}[0-9]{2}$/.test(w || "");
  const isRpt = (w) => /^R?[+-]\d{2}$/.test(w || "");

  function callFrom(row) {
    const w = words(row.text);
    const slot = Number(row.slot) || 0;
    const parityEven = slotIdx(slot) % 2 === 0;
    let dx = "", grid = "", next = 1;
    if (w[0] === "CQ") {
      // CQ [DX|NA|...] CALL [GRID]
      const rest = w.slice(1);
      if (rest.length >= 2 && !isGrid(rest[1]) && rest[0].length <= 4 && !/\d/.test(rest[0])) rest.shift();
      dx = rest[0] || ""; grid = isGrid(rest[1]) ? rest[1] : "";
      next = 1;
    } else if (w[0] === myCall && w[1]) {
      dx = w[1];
      const x = w[2] || "";
      if (isGrid(x)) { grid = x; next = 2; }
      else if (/^[+-]\d{2}$/.test(x)) { rptRcvd = parseInt(x, 10); next = 3; }
      else if (/^R[+-]\d{2}$/.test(x)) { rptRcvd = parseInt(x.slice(1), 10); next = 4; }
      else if (x === "RR73" || x === "RRR") next = 5;
      else next = 1;
    } else if (w.length >= 2) {
      dx = w[1]; grid = isGrid(w[2]) ? w[2] : ""; next = 1;
    }
    if (!dx || dx === myCall) return;
    dxCall = dx.replace(/[<>]/g, "");
    dxGrid = grid;
    if (row.snr !== "" && row.snr !== undefined) rptSent = Number(row.snr);
    if (next < 3) rptRcvd = null;
    txEven = !parityEven; // answer in the other slot
    cur = next;
    repeats = 0;
    status = `Calling ${dxCall}`;
    if (!enabled) enable(true);
  }

  function onDblClick(e) {
    const r = e.target.closest && e.target.closest("[data-ftx-text]");
    if (!r || !r.closest("#ft8MessagesList")) return;
    callFrom({ text: r.dataset.ftxText, snr: r.dataset.ftxSnr, slot: r.dataset.ftxSlot });
  }

  // ── Auto-sequencing on each slot's decodes ──────────────────────────────
  let lastDecodedSlot = -1;
  function onDecodes(ev) {
    const d = ev.detail || {};
    if (d.mode !== mode) return;
    lastDecodedSlot = slotIdx(d.slotStart);
    if (!enabled || !autoSeq || isOurs(lastDecodedSlot)) return;
    const mine = (d.messages || []).map((m) => ({ m, w: words(m.text) }))
      .filter(({ w }) => w[0] === myCall && w[1]);
    if (!mine.length) return;
    // While calling CQ, the first station answering; otherwise our DX only.
    const hit = cur === 6 ? mine[0] : mine.find(({ w }) => w[1] === dxCall);
    if (!hit) return;
    const x = hit.w[2] || "";
    const from = hit.w[1];
    if (cur === 6) {
      dxCall = from; dxGrid = isGrid(x) ? x : ""; rptSent = Math.round(hit.m.snr);
      txEven = !(lastDecodedSlot % 2 === 0);
    }
    let next = cur;
    if (isGrid(x)) next = 2;
    else if (/^[+-]\d{2}$/.test(x)) { rptRcvd = parseInt(x, 10); next = 3; }
    else if (/^R[+-]\d{2}$/.test(x)) { rptRcvd = parseInt(x.slice(1), 10); next = 4; }
    else if (x === "RR73" || x === "RRR") next = 5;
    else if (x === "73") { logQso(); next = 0; }
    if (next !== cur) { cur = next; repeats = 0; }
    if (next === 0) { status = `QSO with ${dxCall} complete`; cur = 6; enable(false); return; }
    resend();
  }

  function logQso() {
    if (!dxCall) return;
    const q = { t: new Date().toISOString().slice(0, 16).replace("T", " "), mode, dx: dxCall, grid: dxGrid,
      sent: rpt, rcvd: rptRcvd === null ? "" : fmtReport(rptRcvd) };
    if (log.length && log[0].dx === q.dx && log[0].t === q.t) return;
    log = [q, ...log].slice(0, 50);
    save("log", log);
  }

  // ── The transmit loop ──────────────────────────────────────────────────
  let sentSlot = -1;
  let timer = null;
  let txEndTimer = null;

  // A reply decoded in the first moments of our slot changed the message:
  // replace what is going out now (a late start, still within the window).
  async function resend() {
    if (!enabled) return;
    const now = Date.now() / 1000;
    const idx = slotIdx(now);
    if (!isOurs(idx) || sentSlot !== idx || now - idx * P > lateLimit()) return;
    if (msgText(cur) === sentText || !msgText(cur)) return;
    transmitting = false;
    await send(idx, true);
  }
  async function tick() {
    if (!enabled || transmitting) return;
    const now = Date.now() / 1000;
    const idx = slotIdx(now);
    if (!isOurs(idx) || sentSlot === idx) return;
    const into = now - idx * P;
    // On time with the current message, like WSJT-X. The previous slot's
    // decodes land a second or two into ours; when they change the message,
    // onDecodes() sends the new one at once (see resend()).
    if (into > lateLimit()) { sentSlot = idx; return; } // too late for this one
    await send(idx);
  }

  // How late into our slot a transmission may still start and decode.
  const lateLimit = () => (mode === "FT4" ? 0.9 : 2.0);

  let sentText = "";
  async function send(idx, replacing = false) {
    const text = msgText(cur);
    if (!text) { status = "Choose a station (double-click a decode) or call CQ"; return; }
    // Give up on a message nobody answers: 8 times, CQ 20 times; RR73 twice.
    const limit = cur === 6 ? 20 : cur === 4 ? 2 : cur === 5 ? 1 : 8;
    if (repeats >= limit) {
      if (cur === 4) logQso();
      status = cur === 4 || cur === 5 ? `QSO with ${dxCall} complete` : `No answer after ${repeats} tries`;
      enable(false);
      return;
    }
    sentSlot = idx;
    transmitting = true;
    sentText = text;
    try {
      const a = await ftxAudio(mode, text, Math.max(200, Math.min(2900, Number(txHz) || 1500)));
      if (!a) { status = `Cannot encode "${text}"`; enable(false); return; }
      const at = Math.max(Date.now() + 120, (idx * P + TX_START_S) * 1000);
      const r = await fetch(`/rig/txplay?rate=${a.sampleRate}&at=${Math.round(at)}`, {
        method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: a.samples.buffer,
      }).then((x) => x.json()).catch(() => ({}));
      if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; enable(false); return; }
      if (!replacing) repeats++;
      status = `TX ${mode} ${text}`;
      if (cur === 5) { logQso(); }
      // RR73 / 73 once sent: listen for their 73, then stop.
      clearTimeout(txEndTimer);
      txEndTimer = setTimeout(() => { transmitting = false; }, a.durationMs + Math.max(0, at - Date.now()));
    } catch (e) {
      status = "TX error"; transmitting = false;
    }
  }

  async function enable(on) {
    if (on && !myCall) { status = NO_CALL; enabled = false; return; }
    enabled = on;
    if (on) {
      // Digital modes go out through the USB codec: the rig in USB-D.
      await post("dataMode", 1);
      sentSlot = -1;
      if (!status || /complete|No answer|Choose/.test(status)) status = "TX enabled";
    } else {
      await post("txHalt", 1);
      transmitting = false;
    }
  }

  function halt() {
    enable(false);
    status = "Halted";
  }

  function callCq() {
    dxCall = ""; dxGrid = ""; rptRcvd = null; cur = 6; repeats = 0;
    if (!enabled) enable(true);
  }

  onMount(() => useOperator());
  onMount(() => {
    window.addEventListener("ftx-decodes", onDecodes);
    document.addEventListener("dblclick", onDblClick);
    timer = setInterval(tick, 100);
  });
  onDestroy(() => {
    window.removeEventListener("ftx-decodes", onDecodes);
    document.removeEventListener("dblclick", onDblClick);
    clearInterval(timer);
    if (enabled) post("txHalt", 1);
  });
</script>

<div class="ftxtx">
  <div class="row">
    <button class="b big" class:armed={enabled} on:click={() => enable(!enabled)}
      title="Transmit the current message in each of our slots">{enabled ? "TX ON" : "Enable TX"}</button>
    <button class="b" on:click={halt} title="Stop transmitting now">Halt</button>
    <button class="b" on:click={callCq}>CQ</button>
    <label class="lab"><input type="checkbox" bind:checked={autoSeq} /> Auto seq</label>
    <span class="lab">Slot</span>
    <button class="b" class:on={txEven} on:click={() => (txEven = true)} title="Transmit in 00/30 s (FT8)">1st</button>
    <button class="b" class:on={!txEven} on:click={() => (txEven = false)} title="Transmit in 15/45 s (FT8)">2nd</button>
    <span class="lab">TX Hz</span>
    <input class="num" type="number" min="200" max="2900" step="10" bind:value={txHz} />
  </div>
  <div class="row">
    <span class="lab">My call</span>
    <span class="val" title="Rig → Operator details">{myCall || "—"}</span>
    <span class="lab">Grid</span>
    <span class="val" title="Rig → Operator details">{myGrid || "—"}</span>
    <span class="lab">DX</span>
    <input class="txt" bind:value={dxCall} on:input={() => (dxCall = dxCall.toUpperCase())} on:keydown|stopPropagation />
    <span class="lab">{dxGrid}</span>
    <span class="lab">Rpt</span>
    <input class="num short" type="number" min="-30" max="49" bind:value={rptSent} />
    {#if rptRcvd !== null}<span class="lab">Rcvd {fmtReport(rptRcvd)}</span>{/if}
  </div>
  <div class="msgs">
    {#each [1, 2, 3, 4, 5, 6] as k}
      <button class="msg" class:on={cur === k} disabled={!msgs[k]} on:click={() => { cur = k; repeats = 0; }}>
        <span class="k">Tx{k}</span> {msgs[k] || "—"}
      </button>
    {/each}
  </div>
  <div class="row">
    <span class="status" class:tx={transmitting}>{status || "Double-click a decode to call that station, or press CQ."}</span>
  </div>
  {#if log.length}
    <div class="log">
      {#each log.slice(0, 4) as q}
        <div>{q.t} {q.mode} {q.dx} {q.grid} sent {q.sent} rcvd {q.rcvd}</div>
      {/each}
    </div>
  {/if}
</div>

<style>
  .ftxtx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-bottom: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .b { padding: 2px 8px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); }
  .b.on { color: #06222a; background: linear-gradient(to bottom left, #a3eced, #4fb8c4); border-color: #a3eced; }
  .b.big { min-width: 84px; font-weight: 700; }
  .b.armed { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .txt, .num { padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; width: 90px; }
  .short { width: 56px; }
  .num { width: 64px; }
  .msgs { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: 4px; }
  .msg { text-align: left; padding: 2px 6px; border-radius: 4px; color: #d6dde6; font-family: ui-monospace, monospace;
    background: rgba(0, 0, 0, 0.35); border: 1px solid #3a4656; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  .msg.on { border-color: #ff8a7a; color: #fff; background: rgba(179, 38, 30, 0.45); }
  .msg:disabled { opacity: 0.45; }
  .k { color: #9fb3c8; margin-right: 4px; }
  .val { color: #e6f0ff; font-family: ui-monospace, monospace; min-width: 48px; }
  .status { color: #a3eced; }
  .status.tx { color: #ffb4a8; font-weight: 700; }
  .log { color: #9fb3c8; font-family: ui-monospace, monospace; font-size: 11px; }
</style>
