<script>
  // Rig station panel (Desktop PhantomSDR+ with the transceiver as the
  // receiver): the rig's own receive controls, read and set through the local
  // stand-in server's /rig/state and /rig/set, which talk CI-V to the rig.
  // Frequency, mode and filter width stay with the page's usual controls -
  // the Desktop rig sync carries those both ways.
  import { onMount, onDestroy } from "svelte";
  import RemoteVoice from "./RemoteVoice.svelte";
  // Opened over the network (a browser, not the Desktop app): the operator's
  // microphone is here, so PTT is voice from this browser (RemoteVoice).
  const remote = typeof navigator !== "undefined" && !/Electron\//.test(navigator.userAgent);

  let st = {};
  let error = "";
  let timer = null;
  // A control being moved is not overwritten by a poll that left before it.
  const touched = new Map();
  const sendTimers = new Map();

  // Reactive, so the template re-checks every control when a poll lands.
  $: has = (k) => st && st[k] !== undefined && st[k] !== null && !(st.unsupported || []).includes(k);
  const pct = (v) => Math.round((Number(v) || 0) / 255 * 100);

  async function poll() {
    try {
      const r = await fetch("/rig/state", { cache: "no-store" });
      const j = await r.json();
      const now = Date.now();
      for (const [k, t] of touched) if (now - t < 2500) j[k] = st[k];
      st = j;
      error = j.connected === false ? "Rig not connected" : "";
    } catch (e) {
      error = "No answer from the rig station";
    }
  }

  async function set(key, value) {
    touched.set(key, Date.now());
    st = { ...st, [key]: value };
    try {
      const r = await fetch("/rig/set", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ key, value }),
      });
      const j = await r.json();
      if (!j.ok) error = j.error || "The rig refused that";
      else error = "";
    } catch (e) {
      error = "No answer from the rig station";
    }
  }

  // Sliders send while dragging, at most every 120 ms.
  function slide(key, value) {
    touched.set(key, Date.now());
    st = { ...st, [key]: value };
    clearTimeout(sendTimers.get(key));
    sendTimers.set(key, setTimeout(() => set(key, value), 120));
  }

  // ── Transmit ──────────────────────────────────────────────────────────
  // /rig/meters is polled 4 times a second: it carries the PTT state and the
  // TX meters, and it is the heartbeat without which the server drops PTT.
  let tx = {};
  let meterTimer = null;
  let cwText = "";
  let cwSent = "";
  async function pollMeters() {
    try {
      tx = await (await fetch("/rig/meters", { cache: "no-store" })).json();
    } catch (e) {}
  }
  async function setPtt(on) {
    tx = { ...tx, tx: on, txSince: on ? Date.now() : 0 };
    await set("ptt", on ? 1 : 0);
    pollMeters();
  }
  // Hold-to-talk: PTT while the button is held.
  // Only a hold that started here ends here: a mouseleave alone (the
  // pointer resting where the button moves to when the rig keys up) must not
  // drop someone else's transmission - a remote operator's voice, a TX panel.
  let holding = false;
  function holdStart(e) { e.preventDefault(); holding = true; setPtt(true); }
  function holdEnd() { if (holding) { holding = false; setPtt(false); } }
  // TONE: tone on + PTT, or both off.
  let toneOn = false;
  async function toggleTone() {
    toneOn = !toneOn;
    if (toneOn) { await set("txTone", 1500); await setPtt(true); }
    else { await setPtt(false); await set("txTone", 0); }
  }
  $: if (toneOn && tx.tx === false && tx.lastStop) toneOn = false;
  async function sendCw() {
    const t = cwText.trim();
    if (!t) return;
    cwSent = t;
    cwText = "";
    await set("cw", t);
  }
  $: wpm = Math.round(6 + (Number(st.keySpeed) || 0) * 42 / 255);
  $: totLeft = tx.tx && tx.txSince ? Math.max(0, Math.round((tx.totMs - (Date.now() - tx.txSince)) / 1000)) : null;
  const meterPct = (v, max) => Math.max(0, Math.min(100, (Number(v) || 0) / max * 100));
  const METERS = [
    { k: "po", label: "Po", max: 100, unit: "W" },
    { k: "swr", label: "SWR", max: 3, unit: "", fmt: (v) => (v || 1).toFixed(1) },
    { k: "alc", label: "ALC", max: 100, unit: "%" },
    { k: "comp", label: "COMP", max: 30, unit: "dB" },
    { k: "id", label: "Id", max: 25, unit: "A" },
  ];

  onMount(() => {
    poll();
    timer = setInterval(poll, 1500);
    pollMeters();
    meterTimer = setInterval(pollMeters, 250);
  });
  onDestroy(() => { clearInterval(timer); clearInterval(meterTimer); });

  const SLIDERS = [
    { k: "rf", label: "RF gain", fmt: pct },
    { k: "sql", label: "Squelch", fmt: pct },
    { k: "af", label: "AF (spkr)", fmt: pct },
  ];
</script>

<div class="rig-panel">
  <div class="rig-head">
    <span class="rig-title">RIG</span>
    {#if st.rig && st.rig.hz}
      <span class="rig-sub">{(st.rig.hz / 1000).toFixed(3)} kHz · {st.rig.mode || ""}</span>
    {/if}
    {#if st.radio && st.radio.name && !st.radio.tested}
      <span class="rig-untested" title="Its menu numbers and levels come from Icom's CI-V reference guide; nobody has tried them on this radio yet">{st.radio.name}: from Icom's guide, not yet tested</span>
    {:else if st.connected && st.radio && !st.radio.name}
      <span class="rig-untested" title="Basic control works on any Icom; the Mic switch and the network DATA MOD need this radio's menu numbers">This radio's settings are not known: no Mic switch</span>
    {/if}
    {#if st.operator && st.youHold === false}
      <span class="rig-held" title="Only one operator at a time; you can listen">Listening - the rig is held by {st.operator}</span>
    {/if}
    {#if error}<span class="rig-err">{error}</span>{/if}
  </div>

  <div class="rig-grid">
    <!-- Filter, AGC, front end -->
    <div class="rig-group">
      {#if has("filter")}
        <div class="rig-row">
          <span class="rig-lab">FIL</span>
          {#each [1, 2, 3] as f}
            <button class="rig-btn" class:on={st.filter === f} on:click={() => set("filter", f)}>{f}</button>
          {/each}
        </div>
      {/if}
      {#if has("agc")}
        <div class="rig-row">
          <span class="rig-lab">AGC</span>
          {#each [[1, "F"], [2, "M"], [3, "S"]] as [v, t]}
            <button class="rig-btn" class:on={st.agc === v} on:click={() => set("agc", v)}>{t}</button>
          {/each}
        </div>
      {/if}
      <div class="rig-row">
        {#if has("preamp")}
          <span class="rig-lab">P.AMP</span>
          {#each [[0, "OFF"], [1, "1"], [2, "2"]] as [v, t]}
            <button class="rig-btn" class:on={st.preamp === v} on:click={() => set("preamp", v)}>{t}</button>
          {/each}
        {/if}
        {#if has("att")}
          <button class="rig-btn wide" class:on={st.att === 1} on:click={() => set("att", st.att ? 0 : 1)}>ATT 20</button>
        {/if}
      </div>
    </div>

    <!-- Noise and notch -->
    <div class="rig-group">
      {#each [["nb", "NB", "nbLevel"], ["nr", "NR", "nrLevel"]] as [k, t, lk]}
        {#if has(k)}
          <div class="rig-row">
            <button class="rig-btn wide" class:on={st[k] === 1} on:click={() => set(k, st[k] ? 0 : 1)}>{t}</button>
            {#if has(lk)}
              <input type="range" min="0" max="255" value={st[lk]} on:input={(e) => slide(lk, +e.target.value)} />
              <span class="rig-val">{pct(st[lk])}%</span>
            {/if}
          </div>
        {/if}
      {/each}
      <div class="rig-row">
        {#if has("anf")}
          <button class="rig-btn wide" class:on={st.anf === 1} on:click={() => set("anf", st.anf ? 0 : 1)}>A-NOTCH</button>
        {/if}
        {#if has("mnf")}
          <button class="rig-btn wide" class:on={st.mnf === 1} on:click={() => set("mnf", st.mnf ? 0 : 1)}>M-NOTCH</button>
        {/if}
      </div>
    </div>

    <!-- Twin PBT -->
    <div class="rig-group">
      {#each [["pbtIn", "PBT IN"], ["pbtOut", "PBT OUT"]] as [k, t]}
        {#if has(k)}
          <div class="rig-row">
            <span class="rig-lab">{t}</span>
            <input type="range" min="0" max="255" value={st[k]} on:input={(e) => slide(k, +e.target.value)} />
            <span class="rig-val">{(st[k] ?? 128) - 128 > 0 ? "+" : ""}{(st[k] ?? 128) - 128}</span>
          </div>
        {/if}
      {/each}
      {#if has("pbtIn") || has("pbtOut")}
        <div class="rig-row">
          <button class="rig-btn wide" on:click={() => { set("pbtIn", 128); set("pbtOut", 128); }}>PBT CLEAR</button>
        </div>
      {/if}
    </div>

    <!-- Gains -->
    <div class="rig-group">
      {#each SLIDERS as s}
        {#if has(s.k)}
          <div class="rig-row">
            <span class="rig-lab">{s.label}</span>
            <input type="range" min="0" max="255" value={st[s.k]} on:input={(e) => slide(s.k, +e.target.value)} />
            <span class="rig-val">{s.fmt(st[s.k])}%</span>
          </div>
        {/if}
      {/each}
    </div>

    <!-- VFO -->
    <div class="rig-group">
      <div class="rig-row">
        <span class="rig-lab">VFO</span>
        <button class="rig-btn" on:click={() => set("vfo", "A")}>A</button>
        <button class="rig-btn" on:click={() => set("vfo", "B")}>B</button>
      </div>
      <div class="rig-row">
        <span class="rig-lab"></span>
        <button class="rig-btn wide" on:click={() => set("vfo", "equal")}>A=B</button>
        <button class="rig-btn wide" on:click={() => set("vfo", "swap")}>A/B</button>
        {#if has("split")}
          <button class="rig-btn wide" class:on={st.split === 1} on:click={() => set("split", st.split ? 0 : 1)}>SPLIT</button>
        {/if}
      </div>
    </div>
  </div>

  <!-- Transmit (none on a receiver) -->
  {#if !(st.radio && st.radio.rxOnly)}
  <div class="rig-grid tx-grid">
    <div class="rig-group">
      <div class="rig-row">
        <button class="rig-btn wide tx-btn" class:txon={tx.tx} on:click={() => setPtt(!tx.tx)}
          title="Transmit on / off">{tx.tx ? "TX" : "RX"}</button>
        {#if !remote}
        <button class="rig-btn wide" class:txon={tx.tx}
          on:mousedown={holdStart} on:mouseup={holdEnd} on:mouseleave={holdEnd}
          on:touchstart={holdStart} on:touchend={holdEnd}
          title="Transmit while held">PTT (hold)</button>
        {/if}
        {#if totLeft !== null}<span class="rig-val tot">{totLeft}s</span>{/if}
        <select class="rig-tot" value={Math.round((tx.totMs || 180000) / 60000)} on:change={(e) => set("tot", +e.target.value * 60)}
          title="Time-Out Timer: no transmission lasts longer (a prepared one: its own length + 10 s)">
          {#each [1, 2, 3, 5, 10] as m}<option value={m}>TOT {m} min</option>{/each}
        </select>
        {#if st.radio && st.radio.name}
          <span class="rig-note" title="The radio's own Time-Out Timer, set one step past this one: it stops a transmission even if this app cannot (a crash, a lost network link)">
            {st.radio.tot ? (st.radio.totSec ? "radio " + Math.round(st.radio.totSec / 60) + " min" : "radio: setting…") : "radio: own timer not known"}
          </span>
        {/if}
      </div>
      {#if remote}
        <div class="rig-row"><RemoteVoice /></div>
      {/if}
      <div class="rig-row">
        {#if has("atu")}
          <button class="rig-btn wide" on:click={() => set("atuTune", 1)} title="The internal tuner tunes (a short carrier)">TUNE</button>
          <button class="rig-btn wide" class:on={st.atu >= 1} on:click={() => set("atu", st.atu ? 0 : 1)}>ATU</button>
        {/if}
      </div>
      <div class="rig-row">
        <button class="rig-btn wide" class:on={toneOn} on:click={toggleTone}
          title="A steady 1500 Hz tone into the rig's USB audio, keyed (digital-mode TUNE)">TONE</button>
        <span class="rig-lab">TX level</span>
        <input type="range" min="0" max="100" value={tx.txLevel ?? 30}
          on:input={(e) => { tx = { ...tx, txLevel: +e.target.value }; slide("txLevel", +e.target.value); }}
          title="Level of generated audio (TONE, digital modes) into the rig: keep ALC low" />
        <span class="rig-val">{tx.txLevel ?? 30}%</span>
      </div>
      {#if tx.lastStop && !tx.tx}<div class="rig-row"><span class="rig-note">Last PTT off: {tx.lastStop}</span></div>{/if}
    </div>

    <div class="rig-group">
      {#if has("power")}
        <div class="rig-row">
          <span class="rig-lab">Power</span>
          <input type="range" min="0" max="255" value={st.power} on:input={(e) => slide("power", +e.target.value)} />
          <span class="rig-val">{pct(st.power)}%</span>
        </div>
      {/if}
      {#if has("micSource")}
        <div class="rig-row">
          <span class="rig-lab">Mic</span>
          <button class="rig-btn wide" class:on={st.micSource === "pc"} on:click={() => set("micSource", "pc")} title="The PC microphone, through the rig's USB audio">PC</button>
          <button class="rig-btn wide" class:on={st.micSource === "rig"} on:click={() => set("micSource", "rig")} title="The rig's own microphone">RIG</button>
        </div>
      {/if}
      {#if st.micSource === "pc"}
        <div class="rig-row">
          <span class="rig-lab">PC gain</span>
          <input type="range" min="0" max="400" value={tx.pcMicGain ?? 100} on:input={(e) => { tx = { ...tx, pcMicGain: +e.target.value }; slide("pcMicGain", +e.target.value); }} />
          <span class="rig-val">{tx.pcMicGain ?? 100}%</span>
        </div>
      {:else if has("micGain")}
        <div class="rig-row">
          <span class="rig-lab">Mic gain</span>
          <input type="range" min="0" max="255" value={st.micGain} on:input={(e) => slide("micGain", +e.target.value)} />
          <span class="rig-val">{pct(st.micGain)}%</span>
        </div>
      {/if}
    </div>

    <div class="rig-group">
      {#each METERS as m}
        <div class="rig-row meter-row">
          <span class="rig-lab">{m.label}</span>
          <div class="meter"><div class="meter-fill" class:hot={m.k === "swr" && tx.swr >= 2} style="width: {tx.tx ? meterPct(tx[m.k], m.k === "po" && tx.poMax ? tx.poMax : m.max) : 0}%"></div></div>
          <span class="rig-val">{tx.tx && tx[m.k] != null ? (m.fmt ? m.fmt(tx[m.k]) : Math.round(tx[m.k])) + m.unit : "–"}</span>
        </div>
      {/each}
    </div>

    <div class="rig-group cw-group">
      <div class="rig-row">
        <span class="rig-lab">CW</span>
        <input class="cw-input" type="text" maxlength="120" placeholder="text to send" bind:value={cwText}
          on:keydown={(e) => { if (e.key === "Enter") sendCw(); e.stopPropagation(); }} />
        <button class="rig-btn" on:click={sendCw}>SEND</button>
        <button class="rig-btn" on:click={() => set("cwStop", 1)}>STOP</button>
      </div>
      {#if has("keySpeed")}
        <div class="rig-row">
          <span class="rig-lab">{wpm} WPM</span>
          <input type="range" min="0" max="255" value={st.keySpeed} on:input={(e) => slide("keySpeed", +e.target.value)} />
        </div>
      {/if}
      {#if has("breakIn")}
        <div class="rig-row">
          <span class="rig-lab">BK-IN</span>
          {#each [[0, "OFF"], [1, "SEMI"], [2, "FULL"]] as [v, t]}
            <button class="rig-btn" class:on={st.breakIn === v} on:click={() => set("breakIn", v)}>{t}</button>
          {/each}
        </div>
      {/if}
      {#if cwSent}<div class="rig-row"><span class="rig-note">Sent: {cwSent}</span></div>{/if}
    </div>
  </div>
  {/if}
</div>

<style>
  .rig-panel { width: 100%; color: #d6dde6; font-size: 13px; }
  .rig-head { display: flex; align-items: baseline; gap: 12px; margin-bottom: 8px; }
  .rig-title { font-weight: 700; letter-spacing: 0.12em; color: #a3eced; }
  .rig-untested { margin-left: 10px; font-size: 11px; color: #ffd27a; }
  .rig-held { margin-left: 10px; font-size: 11px; color: #ffb4a8; }
  .rig-tot { font-size: 11px; padding: 1px 4px; border-radius: 4px; color: #d6dde6; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .rig-sub { color: #9fb3c8; font-variant-numeric: tabular-nums; }
  .rig-err { color: #f59e8b; margin-left: auto; }
  .rig-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(250px, 1fr)); gap: 10px 14px; }
  .rig-group {
    display: flex; flex-direction: column; gap: 6px; padding: 8px 10px;
    border-radius: 6px; background: rgba(10, 14, 20, 0.45);
    box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6), inset 1px -1px 1px rgba(255, 255, 255, 0.05);
  }
  .rig-row { display: flex; align-items: center; gap: 6px; min-height: 26px; }
  .rig-lab { min-width: 50px; color: #9fb3c8; font-size: 12px; white-space: nowrap; }
  .rig-val { min-width: 38px; text-align: right; font-variant-numeric: tabular-nums; color: #cfe8ff; }
  .rig-btn {
    min-width: 30px; padding: 2px 8px; border-radius: 4px; font-size: 12px; color: #d6dde6;
    background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5);
  }
  .rig-btn.wide { min-width: 58px; }
  .rig-btn:hover { border-color: #6b7d93; }
  .rig-btn.on { color: #06222a; background: linear-gradient(to bottom left, #a3eced, #4fb8c4); border-color: #a3eced; }
  input[type="range"] { flex: 1 1 auto; min-width: 70px; width: 100%; accent-color: #4fb8c4; }
  .tx-grid { margin-top: 10px; }
  /* Same size as TUNE (.wide); only the weight marks it. */
  .tx-btn { font-weight: 700; }
  .rig-btn.txon { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .tot { color: #ffb4a8; }
  .rig-note { color: #9fb3c8; font-size: 11px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .meter-row { min-height: 18px; }
  .meter { flex: 1 1 auto; height: 8px; border-radius: 3px; background: rgba(0, 0, 0, 0.5);
    box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.7); overflow: hidden; }
  .meter-fill { height: 100%; background: linear-gradient(to right, #4fb8c4, #a3eced); transition: width 0.15s; }
  .meter-fill.hot { background: linear-gradient(to right, #f0a35a, #f06a5a); }
  .cw-input { flex: 1 1 auto; min-width: 80px; padding: 2px 6px; border-radius: 4px; font-size: 12px;
    color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; text-transform: uppercase; }
</style>
