<script>
  // JS8 transmit for the rig station (Desktop PhantomSDR+ with the
  // transceiver as the receiver), under the JS8 decoder window. Frames go out
  // one per slot of the window's submode, in consecutive slots, each starting
  // at the submode's start delay after the boundary - as JS8Call sends them.
  import { onMount, onDestroy } from "svelte";
  import { JS8_SUBMODES, js8Frames, js8Tones, js8Audio } from "./tx/js8.js";
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";

  export let submode = 0;

  const LS = "rigJs8Tx.";
  const load = (k, d) => { try { const v = localStorage.getItem(LS + k); return v === null ? d : JSON.parse(v); } catch (_) { return d; } };
  const save = (k, v) => { try { localStorage.setItem(LS + k, JSON.stringify(v)); } catch (_) {} };

  // From Rig → Operator details (JS8 heartbeats carry a 4-character locator).
  $: myCall = $operator.call;
  $: myGrid = $operator.grid.slice(0, 4);
  let hz = load("hz", 1500);
  $: save("hz", hz);

  let to = "@ALLCALL";
  let text = "";
  let status = "";
  let queue = [];        // frames waiting for their slots
  let busyUntil = 0;     // epoch ms the current frame ends
  let timer = null;

  $: sm = JS8_SUBMODES[submode] || JS8_SUBMODES[0];

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  function enqueue(msg, label) {
    if (!myCall) { status = NO_CALL; return; }
    if (queue.length || Date.now() < busyUntil) { status = "Still sending the previous message"; return; }
    const frames = js8Frames(msg);
    if (!frames) { status = "Cannot pack that (callsign or grid?)"; return; }
    queue = frames.map((f) => ({ ...f, label }));
    status = `Queued: ${label} (${frames.length} frame${frames.length > 1 ? "s" : ""})`;
    post("dataMode", 1);
  }

  const sendHb = () => enqueue({ kind: "hb", from: myCall, grid: myGrid }, "HB");
  const sendCq = () => enqueue({ kind: "cq", from: myCall, grid: myGrid }, "CQ");
  function sendText() {
    const t = text.trim();
    if (!t || !to.trim()) return;
    enqueue({ kind: "directed", from: myCall, to: to.trim().toUpperCase(), text: t }, `${to.trim().toUpperCase()} ${t.toUpperCase()}`);
    text = "";
  }
  const sendCmd = (c) => enqueue({ kind: "directed", from: myCall, to: to.trim().toUpperCase(), text: c }, `${to.trim().toUpperCase()} ${c}`);

  async function halt() {
    queue = [];
    busyUntil = 0;
    await post("txHalt", 1);
    status = "Halted";
  }

  let sending = false;
  async function tick() {
    if (!queue.length || sending || Date.now() < busyUntil - 300) return;
    const P = sm.period;
    const now = Date.now() / 1000;
    const slot = Math.floor(now / P);
    // Next boundary we can still make (a frame needs a moment to build).
    const start = (now - slot * P < 0.05 ? slot : slot + 1) * P;
    if (start * 1000 - Date.now() > 1500) return; // build it shortly before
    sending = true;
    try {
      const f = queue[0];
      const tones = await js8Tones(f, submode);
      if (!tones) { status = "Encoder error"; queue = []; return; }
      const samples = js8Audio(tones, submode, Math.max(300, Math.min(2700, Number(hz) || 1500)), 12000);
      const at = Math.round((start + sm.startDelay) * 1000);
      const r = await fetch(`/rig/txplay?rate=12000&at=${at}`, {
        method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: samples.buffer,
      }).then((x) => x.json()).catch(() => ({}));
      if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; queue = []; return; }
      busyUntil = at + r.durMs;
      queue = queue.slice(1);
      status = `TX ${sm.name}: ${f.label}${queue.length ? ` (${queue.length} more)` : ""}`;
    } finally { sending = false; }
  }

  onMount(() => { timer = setInterval(tick, 100); return useOperator(); });
  onDestroy(() => { clearInterval(timer); if (queue.length || Date.now() < busyUntil) post("txHalt", 1); });
</script>

<div class="js8tx">
  <div class="row">
    <span class="lab">JS8 TX ({sm.name})</span>
    <span class="lab">My call</span>
    <span class="val" title="Rig → Operator details">{myCall || "—"}</span>
    <span class="lab">Grid</span>
    <span class="val" title="Rig → Operator details">{myGrid || "—"}</span>
    <span class="lab">Hz</span>
    <input class="in short" type="number" min="300" max="2700" step="10" bind:value={hz} />
    <button class="b" on:click={sendHb}>HB</button>
    <button class="b" on:click={sendCq}>CQ</button>
    <button class="b" on:click={halt}>Halt</button>
  </div>
  <div class="row">
    <span class="lab">To</span>
    <input class="in" bind:value={to} on:input={() => (to = to.toUpperCase())} on:keydown|stopPropagation placeholder="@ALLCALL / call" />
    <input class="in wide" bind:value={text} on:keydown|stopPropagation on:keydown={(e) => e.key === "Enter" && sendText()} placeholder="text (A-Z 0-9 and - + / ? . only)" />
    <button class="b" on:click={sendText}>Send</button>
  </div>
  <div class="row">
    {#each ["SNR?", "73", "RR", "ACK", "AGN?", "GRID?"] as c}
      <button class="b small" on:click={() => sendCmd(c)} title={`${to} ${c}`}>{c}</button>
    {/each}
    <span class="status">{status}</span>
  </div>
</div>

<style>
  .js8tx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .in { width: 86px; padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .in.short { width: 58px; }
  .in.wide { flex: 1 1 180px; width: auto; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); }
  .b.small { padding: 1px 7px; }
  .status { color: #a3eced; }
  .val { color: #e6f0ff; font-family: ui-monospace, monospace; min-width: 48px; }
</style>
