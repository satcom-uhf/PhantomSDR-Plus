<script>
  // RADE (FreeDV) voice transmit for the rig station, in the RADE window.
  // The PC microphone at 16 kHz; the Desktop app encodes it with rade_c and
  // sends it to the rig (USB sound card or network).
  //   Record + TX recording: a message spoken first, then sent as a whole.
  //   TALK: live - the microphone goes out as you speak (~0.2 s behind);
  //   TALK again ends the over (RADE's end-of-over frame, then PTT off).
  import { onDestroy, onMount } from "svelte";
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";
  import { startReporting } from "./freedv-report.js";

  /** 1 or 2 (RADE V2 is FreeDV's development waveform). */
  export let version = 1;

  const LS = "rigRadeTx.";
  let micId = localStorage.getItem(LS + "mic") || "";
  let mics = [];
  let status = "";
  let level = 0; // mic peak, 0..1
  let recording = false;
  let rec = []; // Float32 chunks at 16 kHz
  let recSec = 0;
  let sending = false;
  let talking = false;
  let ws = null;
  let ctx = null, src = null, proc = null, stream = null;
  let mode = null; // "rec" | "live" while the mic is open
  const MAX_REC_S = 60;

  // ── FreeDV Reporter (qso.freedv.org): this station, when switched on ─────
  let report = localStorage.getItem(LS + "report") === "1";
  let reportMsg = localStorage.getItem(LS + "reportMsg") || "";
  let reportStatus = "";
  let reporter = null;
  let reportTimer = null;
  $: localStorage.setItem(LS + "report", report ? "1" : "0");
  $: localStorage.setItem(LS + "reportMsg", reportMsg);
  $: canReport = !!($operator.call && $operator.grid);
  $: if (report && canReport && !reporter) startReport();
  $: if ((!report || !canReport) && reporter) stopReport();
  // On the air: only RADE V1 is a FreeDV mode the reporter knows ("RADEV1").
  $: if (reporter) reporter.setTx(version === 1 && (talking || sending));
  $: if (reporter) reporter.setMessage(reportMsg);
  function startReport() {
    reporter = startReporting({
      callsign: $operator.call,
      grid: $operator.grid,
      version: "Desktop PhantomSDR+ RXTX",
      os: /Win/.test(navigator.platform) ? "Windows" : /Mac/.test(navigator.platform) ? "macOS" : "Linux",
      onStatus: (s) => (reportStatus = s),
    });
    const freq = async () => {
      try { const st = await (await fetch("/rig/state")).json(); if (st.rig && st.rig.hz) reporter && reporter.setFreq(st.rig.hz); } catch (_) {}
    };
    freq();
    reportTimer = setInterval(freq, 3000);
  }
  function stopReport() {
    clearInterval(reportTimer);
    if (reporter) reporter.stop();
    reporter = null;
    reportStatus = "";
  }

  async function listMics() {
    try {
      const devs = await navigator.mediaDevices.enumerateDevices();
      mics = devs.filter((d) => d.kind === "audioinput");
    } catch (_) { mics = []; }
  }

  async function openMic(onBlock) {
    stream = await navigator.mediaDevices.getUserMedia({
      audio: { deviceId: micId ? { exact: micId } : undefined, echoCancellation: false, noiseSuppression: false, autoGainControl: false, channelCount: 1 },
    });
    await listMics();
    ctx = new AudioContext({ sampleRate: 16000 });
    src = ctx.createMediaStreamSource(stream);
    proc = ctx.createScriptProcessor(1024, 1, 1);
    proc.onaudioprocess = (e) => {
      const x = e.inputBuffer.getChannelData(0);
      let pk = 0;
      for (let i = 0; i < x.length; i++) pk = Math.max(pk, Math.abs(x[i]));
      level = Math.max(pk, level * 0.85);
      onBlock(Float32Array.from(x));
    };
    src.connect(proc);
    proc.connect(ctx.destination); // (silent: the processor outputs nothing)
  }

  function closeMic() {
    try { proc && proc.disconnect(); src && src.disconnect(); } catch (_) {}
    if (stream) stream.getTracks().forEach((t) => t.stop());
    if (ctx) ctx.close().catch(() => {});
    ctx = src = proc = stream = null;
    mode = null;
    level = 0;
  }

  const toI16 = (f) => {
    const o = new Int16Array(f.length);
    for (let i = 0; i < f.length; i++) o[i] = Math.max(-32768, Math.min(32767, Math.round(f[i] * 32767)));
    return o;
  };

  // ── Record + TX recording ────────────────────────────────────────────
  async function startRec() {
    if (mode) return;
    rec = []; recSec = 0;
    try {
      await openMic((x) => {
        rec.push(x);
        recSec = rec.reduce((a, b) => a + b.length, 0) / 16000;
        if (recSec >= MAX_REC_S) stopRec();
      });
      mode = "rec"; recording = true; status = "Recording…";
    } catch (err) { status = "Microphone: " + err.message; closeMic(); }
  }
  function stopRec() {
    if (mode !== "rec") return;
    closeMic(); recording = false;
    status = `Recorded ${recSec.toFixed(1)} s`;
  }
  function joined() {
    const n = rec.reduce((a, b) => a + b.length, 0);
    const out = new Float32Array(n);
    let k = 0;
    for (const b of rec) { out.set(b, k); k += b.length; }
    return out;
  }
  async function listen() {
    if (!rec.length) return;
    const x = joined();
    const c = new AudioContext({ sampleRate: 16000 });
    const b = c.createBuffer(1, x.length, 16000);
    b.copyToChannel(x, 0);
    const s = c.createBufferSource();
    s.buffer = b; s.connect(c.destination); s.onended = () => c.close();
    s.start();
  }
  async function txRecording() {
    if (!$operator.call) { status = NO_CALL; return; }
    if (!rec.length || sending) return;
    sending = true; status = "Encoding RADE…";
    try {
      const pcm = toI16(joined());
      const r = await fetch(`/rig/radetx?v=${version}`, { method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: pcm.buffer }).then((x) => x.json());
      if (!r.ok) { status = "TX refused: " + (r.error || "no answer"); sending = false; return; }
      status = `TX RADE V${version}: ${Math.round(r.durMs / 1000)} s`;
      setTimeout(() => { sending = false; status = `Sent (RADE V${version})`; }, r.durMs + 1200);
    } catch (err) { status = "TX: " + err.message; sending = false; }
  }

  // ── Live (TALK) ──────────────────────────────────────────────────────
  async function talk() {
    if (talking) return endOver();
    if (!$operator.call) { status = NO_CALL; return; }
    if (mode) return;
    status = "Starting…";
    ws = new WebSocket(`ws://${location.host}/rig/radelive`);
    ws.binaryType = "arraybuffer";
    ws.onmessage = (e) => {
      let m = {};
      try { m = JSON.parse(e.data); } catch (_) {}
      if (m.error) { status = m.error; stopLive(); }
      if (m.started) status = `ON AIR - RADE V${version} (TALK again to end the over)`;
      if (m.ended) { status = m.aborted ? "Aborted" : "Over ended"; stopLive(); }
    };
    ws.onclose = () => { if (talking) { status = "Link to the rig closed"; stopLive(); } };
    ws.onopen = async () => {
      try {
        await openMic((x) => { if (ws && ws.readyState === 1 && talking) ws.send(toI16(x).buffer); });
        mode = "live"; talking = true;
        ws.send(JSON.stringify({ cmd: "start", v2: version === 2 }));
      } catch (err) { status = "Microphone: " + err.message; stopLive(); }
    };
  }
  function endOver() {
    if (!talking) return;
    talking = false; // stop feeding the mic; the server ends the over (EOO)
    closeMic();
    status = "Ending the over…";
    try { ws.send(JSON.stringify({ cmd: "stop" })); } catch (_) {}
  }
  function stopLive() {
    talking = false;
    if (mode === "live") closeMic();
    try { ws && ws.close(); } catch (_) {}
    ws = null;
  }
  async function abort() {
    if (ws) { try { ws.send(JSON.stringify({ cmd: "abort" })); } catch (_) {} }
    stopLive();
    await fetch("/rig/set", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ key: "txHalt", value: 1 }) }).catch(() => {});
    sending = false;
    status = "Aborted";
  }

  $: localStorage.setItem(LS + "mic", micId);
  onMount(() => { listMics(); return useOperator(); });
  onDestroy(() => { if (talking) endOver(); stopLive(); closeMic(); stopReport(); });
</script>

<div class="radetx">
  <div class="row">
    <span class="lab">RADE V{version} TX</span>
    <select class="in" bind:value={micId} disabled={!!mode} title="Microphone">
      <option value="">Default microphone</option>
      {#each mics as m}<option value={m.deviceId}>{m.label || "Microphone"}</option>{/each}
    </select>
    <div class="meter" title="Microphone level"><div class="fill" class:hot={level > 0.9} style="width:{Math.round(level * 100)}%"></div></div>
  </div>
  {#if version === 2}
    <div class="warn">RADE V2 is FreeDV's development waveform: on-air use is not recommended yet (dummy load only).</div>
  {/if}
  <div class="row">
    <button class="b talk" class:on={talking} disabled={recording || sending} on:click={talk}
      title="Live: click to talk, click again to end the over">{talking ? "■ END OVER" : "🎙 TALK"}</button>
    <span class="sep"></span>
    {#if recording}
      <button class="b rec on" on:click={stopRec}>■ Stop ({recSec.toFixed(0)} s)</button>
    {:else}
      <button class="b rec" disabled={talking || sending} on:click={startRec} title="Record a message (up to {MAX_REC_S} s)">● Record</button>
    {/if}
    <button class="b" disabled={!rec.length || recording} on:click={listen}>▶ Listen</button>
    <button class="b tx" class:on={sending} disabled={!rec.length || recording || sending || talking} on:click={txRecording}>TX recording</button>
    <button class="b" on:click={abort}>Abort</button>
  </div>
  <div class="row">
    <label class="lab chk" title="Show this station on qso.freedv.org (callsign, locator, frequency; Transmitting during RADE V1 overs)">
      <input type="checkbox" bind:checked={report} disabled={!canReport} /> FreeDV Reporter
    </label>
    <input class="in msg" bind:value={reportMsg} on:keydown|stopPropagation placeholder="message (optional)" disabled={!report} />
    <span class="rstat">{!canReport ? "needs callsign and locator: Rig → Operator details" : reportStatus}</span>
  </div>
  <div class="row"><span class="status" class:txing={talking || sending}>{status || ($operator.call ? "Speak into the PC microphone - TX level and ALC in the RIG panel" : NO_CALL)}</span></div>
</div>

<style>
  .radetx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; font-weight: 700; }
  .in { max-width: 260px; padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .meter { flex: 1 1 120px; min-width: 80px; height: 8px; border-radius: 4px; background: rgba(0, 0, 0, 0.5); overflow: hidden; }
  .fill { height: 100%; background: #3fbf6f; }
  .fill.hot { background: #e5484d; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); }
  .b:disabled { opacity: 0.45; }
  .b.talk { min-width: 110px; font-weight: 700; }
  .b.talk.on, .b.tx.on, .b.rec.on { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .sep { width: 10px; }
  .warn { color: #ffd27a; }
  .chk { display: flex; align-items: center; gap: 4px; font-weight: 400; cursor: pointer; }
  .in.msg { flex: 1 1 160px; max-width: 300px; }
  .rstat { color: #9fb3c8; font-size: 11px; }
  .status { color: #a3eced; }
  .status.txing { color: #ffb4a8; font-weight: 700; }
</style>
