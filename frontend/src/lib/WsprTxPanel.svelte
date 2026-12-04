<script>
  // WSPR transmit for the rig station (Desktop PhantomSDR+ with the
  // transceiver as the receiver), under the WSPR decoder window. As WSJT-X:
  // in each 2-minute period, transmit with the chosen probability ("TX %"),
  // starting at second 1 of the even minute; 110.6 s of 4-FSK.
  // With mode="fst4w" (FLDIGI window) the same beacon in FST4W: periods of
  // 120 / 300 / 900 s, starting at second 1 of the period, 4-GFSK.
  import { onMount, onDestroy } from "svelte";
  import { wsprSymbols, wsprAudio, wsprCallOk, WSPR_POWERS } from "./tx/wspr.js";
  import { fst4wSymbols, fst4wAudio, FST4W_TX_PERIODS } from "./tx/fst4w.js";

  /** "wspr" (WSPR-2) or "fst4w" (period from the FLDIGI window). */
  export let mode = "wspr";
  export let period = 120;
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";


  const LS = mode === "fst4w" ? "rigFst4wTx." : "rigWsprTx.";
  const load = (k, d) => { try { const v = localStorage.getItem(LS + k); return v === null ? d : JSON.parse(v); } catch (_) { return d; } };
  const save = (k, v) => { try { localStorage.setItem(LS + k, JSON.stringify(v)); } catch (_) {} };

  // From Rig → Operator details (WSPR-2 sends a 4-character locator).
  $: call = $operator.call;
  $: grid = $operator.grid.slice(0, 4);
  let dbm = load("dbm", 23);
  let pct = load("pct", 20);
  let hz = load("hz", 1500);
  $: save("dbm", dbm); $: save("pct", pct); $: save("hz", hz);

  let enabled = false;
  let status = "";
  let nextTx = null;     // epoch ms of the next planned transmission
  let decidedFor = -1;   // the 2-minute period already decided
  let timer = null;
  let sent = 0;

  $: fst = mode === "fst4w";
  $: P = fst ? Number(period) || 120 : 120;           // period, s
  $: canPeriod = !fst || FST4W_TX_PERIODS.includes(P);
  $: hzMin = fst ? 300 : 1410;
  $: hzMax = fst ? 2700 : 1590;
  $: name = fst ? `FST4W-${P}` : "WSPR-2";
  $: valid = wsprCallOk(call) && /^[A-R]{2}[0-9]{2}$/i.test(grid) && canPeriod;

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  async function tick() {
    if (!enabled) { nextTx = null; return; }
    const now = Date.now();
    const ms = P * 1000;
    const per = Math.floor(now / ms);
    const into = (now - per * ms) / 1000;
    if (decidedFor !== per && into < 0.6) {
      decidedFor = per;
      // The first period after Enable always transmits; then TX % decides.
      const go = sent === 0 || Math.random() * 100 < Number(pct);
      if (go) await transmit(per * ms + 1000);
      else status = `Listening this period (TX ${pct} %)`;
    }
    if (into >= 0.6 && decidedFor !== per) decidedFor = per; // enabled mid-period: wait for the next
    const n = (Math.floor(now / ms) + 1) * ms + 1000;
    nextTx = n;
  }

  async function transmit(at) {
    const f = Math.max(hzMin, Math.min(hzMax, Number(hz) || 1500));
    const sy = fst ? fst4wSymbols(call, grid, Number(dbm)) : wsprSymbols(call, grid, Number(dbm));
    if (!sy) { status = `Callsign or locator cannot be sent in ${fst ? "FST4W" : "WSPR"}`; enabled = false; return; }
    const samples = fst ? fst4wAudio(sy, P, f, 12000) : wsprAudio(sy, f, 12000);
    await post("dataMode", 1);
    const r = await fetch(`/rig/txplay?rate=12000&at=${Math.round(at)}`, {
      method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: samples.buffer,
    }).then((x) => x.json()).catch(() => ({}));
    if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; enabled = false; return; }
    sent++;
    status = `TX ${name}: ${call.toUpperCase()} ${grid.toUpperCase()} ${dbm} dBm (${Math.round(samples.length / 12000)} s)`;
  }

  async function toggle() {
    if (!enabled && !call) { status = NO_CALL; return; }
    enabled = !enabled;
    if (enabled) { sent = 0; decidedFor = -1; status = fst ? `Waiting for the next ${P} s period` : "Waiting for the next even minute"; }
    else { await post("txHalt", 1); status = "Halted"; }
  }

  let nowMs = Date.now();
  onMount(() => { timer = setInterval(() => { nowMs = Date.now(); tick(); }, 200); return useOperator(); });
  onDestroy(() => { clearInterval(timer); if (enabled) post("txHalt", 1); });
  $: countdown = nextTx ? Math.max(0, Math.round((nextTx - nowMs) / 1000)) : null;
</script>

<div class="wsprtx">
  <div class="row">
    <button class="b big" class:armed={enabled} disabled={!valid && !enabled} on:click={toggle}>{enabled ? "TX ON" : "Enable TX"}</button>
    <span class="lab">Call</span>
    <span class="val" title="Rig → Operator details">{call || "—"}</span>
    <span class="lab">Grid</span>
    <span class="val" title="Rig → Operator details">{grid || "—"}</span>
    <span class="lab">dBm</span>
    <select class="in" bind:value={dbm}>{#each WSPR_POWERS as p}<option value={p}>{p}</option>{/each}</select>
    <span class="lab">TX %</span>
    <input class="in short" type="number" min="0" max="100" step="5" bind:value={pct} />
    <span class="lab">Hz</span>
    <input class="in short" type="number" min={hzMin} max={hzMax} step="10" bind:value={hz} />
  </div>
  <div class="row">
    <span class="status">{status || (valid ? `${name}: transmits from second 1 of the period` : !call ? NO_CALL : !canPeriod ? `${name}: too long for one transmission (120, 300 or 900 s)` : "WSPR/FST4W need a plain callsign (max 6) and a locator: Rig → Operator details")}</span>
    {#if enabled && countdown !== null}<span class="lab">next period in {countdown} s</span>{/if}
  </div>
</div>

<style>
  .wsprtx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .in { width: 80px; padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .short { width: 56px; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); }
  .b:disabled { opacity: 0.45; }
  .b.big { min-width: 84px; font-weight: 700; }
  .b.armed { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .status { color: #a3eced; }
  .val { color: #e6f0ff; font-family: ui-monospace, monospace; min-width: 48px; }
</style>
