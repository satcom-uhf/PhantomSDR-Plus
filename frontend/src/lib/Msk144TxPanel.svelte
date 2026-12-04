<script>
  // MSK144 transmit for the rig station, in the FLDIGI window (MSK144
  // variant). As WSJT-X for meteor scatter: pick one of the six standard
  // messages and it goes out in every 1st (or 2nd) T/R period, the frame
  // repeated for the whole period, until Halt. Change the message between
  // periods as the QSO goes on; there is no auto-sequencing.
  import { onMount, onDestroy } from "svelte";
  import { msk144Audio, msk144Bits } from "./tx/msk144.js";
  import { fmtReport } from "./ftxTx.js";
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";

  /** () => the FLDIGI window's effective config (period, center). */
  export let getCfg = () => ({});

  const LS = "rigMskTx.";
  const load = (k, d) => { try { const v = localStorage.getItem(LS + k); return v === null ? d : JSON.parse(v); } catch (_) { return d; } };
  const save = (k, v) => { try { localStorage.setItem(LS + k, JSON.stringify(v)); } catch (_) {} };

  $: myCall = $operator.call;
  $: myGrid = $operator.grid.slice(0, 4);
  let dxCall = "";
  let rptSent = load("rpt", 5);
  let first = load("first", true);
  let cur = 6;
  $: save("rpt", rptSent); $: save("first", first);

  let enabled = false;
  let status = "";
  let decidedFor = -1;
  let timer = null;
  let nowMs = Date.now();
  let cfgTick = 0;

  $: P = cfgTick >= 0 && Number((getCfg() || {}).period) === 30 ? 30 : 15;
  function msgText(k) {
    const r = fmtReport(Number(rptSent));
    if (k === 6 || !dxCall) return k === 6 ? `CQ ${myCall} ${myGrid}` : "";
    return `${dxCall} ${myCall} ${{ 1: myGrid, 2: r, 3: "R" + r, 4: "RRR", 5: "73" }[k]}`;
  }
  $: msgs = (dxCall, myCall, myGrid, rptSent, [1, 2, 3, 4, 5, 6].map((k) => ({ k, text: msgText(k) })));

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  async function tick() {
    nowMs = Date.now();
    cfgTick++; // re-reads the window's period
    if (!enabled) return;
    const ms = P * 1000;
    const per = Math.floor(nowMs / ms);
    const into = nowMs - per * ms;
    const ours = (per % 2 === 0) === !!first;
    if (decidedFor === per || !ours || into > 400) return;
    decidedFor = per;
    const text = msgText(cur);
    if (!msk144Bits(text)) { status = `Cannot send "${text}"`; enabled = false; return; }
    const cfg = getCfg() || {};
    const samples = msk144Audio(text, { centerHz: Number(cfg.center) || 1500, seconds: P - 0.6 });
    await post("dataMode", 1);
    const r = await fetch(`/rig/txplay?rate=12000&at=${per * ms + 100}`, {
      method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: samples.buffer,
    }).then((x) => x.json()).catch(() => ({}));
    if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; enabled = false; return; }
    status = `TX MSK144: ${text}`;
  }

  async function toggle() {
    if (!enabled && !myCall) { status = NO_CALL; return; }
    enabled = !enabled;
    if (enabled) { decidedFor = -1; status = `Waiting for the ${first ? "1st" : "2nd"} period`; }
    else { await post("txHalt", 1); status = "Halted"; }
  }

  onMount(() => { timer = setInterval(tick, 100); return useOperator(); });
  onDestroy(() => { clearInterval(timer); if (enabled) post("txHalt", 1); });
  $: left = (() => { const ms = P * 1000; return Math.ceil((ms - (nowMs % ms)) / 1000); })();
</script>

<div class="msktx">
  <div class="row">
    <button class="b big" class:armed={enabled} on:click={toggle}>{enabled ? "TX ON" : "Enable TX"}</button>
    <span class="lab">MSK144-{P}</span>
    <span class="lab">My call</span><span class="val" title="Rig → Operator details">{myCall || "—"}</span>
    <span class="lab">His call</span>
    <input class="in" bind:value={dxCall} on:input={() => (dxCall = dxCall.toUpperCase())} on:keydown|stopPropagation />
    <span class="lab">Rpt</span>
    <input class="in short" type="number" min="-3" max="29" bind:value={rptSent} />
    <label class="lab"><input type="checkbox" bind:checked={first} /> 1st period</label>
  </div>
  <div class="row msgs">
    {#each msgs as m}
      <label class="msg" class:sel={cur === m.k}>
        <input type="radio" bind:group={cur} value={m.k} disabled={!m.text} />
        <span>Tx{m.k}</span> <span class="val">{m.text || "—"}</span>
      </label>
    {/each}
  </div>
  <div class="row">
    <span class="status">{status || (myCall ? "Pick a message, then Enable TX" : NO_CALL)}</span>
    {#if enabled}<span class="lab">period ends in {left} s</span>{/if}
  </div>
</div>

<style>
  .msktx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .msgs { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: 2px 10px; }
  .msg { display: flex; align-items: center; gap: 5px; color: #9fb3c8; cursor: pointer; }
  .msg.sel .val { color: #ffd27a; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .in { width: 84px; padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .in.short { width: 52px; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); }
  .b.big { min-width: 84px; font-weight: 700; }
  .b.armed { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .status { color: #a3eced; }
  .val { color: #e6f0ff; font-family: ui-monospace, monospace; }
</style>
