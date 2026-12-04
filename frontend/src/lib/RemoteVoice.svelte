<script>
  // Voice from this browser's microphone for a remote operator of the rig
  // station (SSB/AM/FM): press-and-hold (or latch) PTT. The microphone goes
  // to the Desktop app as Opus (WebCodecs, 32 kbit/s) where the browser has
  // it, else as 12 kHz PCM; the app sends it on to the rig and keys PTT
  // (/rig/voice). Inside the Desktop app itself the RIG panel's Mic PC/RIG
  // path is used instead, so this shows only in a remote browser.
  import { onDestroy } from "svelte";

  let talking = false;
  let latch = false;
  let status = "";
  let level = 0;
  let ws = null, ctx = null, src = null, proc = null, stream = null, enc = null;

  const hasOpus = typeof window !== "undefined" && typeof window.AudioEncoder === "function";

  async function openMic(rate) {
    stream = await navigator.mediaDevices.getUserMedia({
      audio: { echoCancellation: true, noiseSuppression: true, autoGainControl: true, channelCount: 1 },
    });
    ctx = new AudioContext({ sampleRate: rate });
    src = ctx.createMediaStreamSource(stream);
    proc = ctx.createScriptProcessor(1024, 1, 1);
    src.connect(proc);
    proc.connect(ctx.destination);
  }
  function closeMic() {
    try { proc && proc.disconnect(); src && src.disconnect(); } catch (_) {}
    if (stream) stream.getTracks().forEach((t) => t.stop());
    if (ctx) ctx.close().catch(() => {});
    if (enc) { try { enc.close(); } catch (_) {} }
    ctx = src = proc = stream = enc = null;
    level = 0;
  }

  async function start() {
    if (talking) return;
    talking = true;
    status = "Starting…";
    try {
      const useOpus = hasOpus && (await window.AudioEncoder.isConfigSupported({ codec: "opus", sampleRate: 48000, numberOfChannels: 1, bitrate: 32000 }).then((r) => r.supported).catch(() => false));
      await openMic(useOpus ? 48000 : 12000);
      ws = new WebSocket(`${location.protocol === "https:" ? "wss" : "ws"}://${location.host}/rig/voice`);
      ws.binaryType = "arraybuffer";
      ws.onmessage = (e) => {
        let m = {};
        try { m = JSON.parse(e.data); } catch (_) {}
        if (m.error) { status = m.error; stop(true); }
        if (m.started) status = "ON AIR";
        if (m.ended) {
          status = m.reason === "timeout" ? "Stopped: Time-Out Timer" : m.reason ? "Stopped: " + m.reason : m.aborted ? "Aborted" : "";
          cleanup();
        }
      };
      ws.onclose = () => { if (talking) { status = "Link to the rig closed"; cleanup(); } };
      await new Promise((res, rej) => { ws.onopen = res; setTimeout(() => rej(new Error("no answer from the rig")), 5000); });
      if (useOpus) {
        enc = new window.AudioEncoder({
          output: (chunk) => { if (ws && ws.readyState === 1) { const b = new Uint8Array(chunk.byteLength); chunk.copyTo(b); ws.send(b); } },
          error: (err) => { status = "Encoder: " + err.message; },
        });
        enc.configure({ codec: "opus", sampleRate: 48000, numberOfChannels: 1, bitrate: 32000, opus: { frameDuration: 20000 } });
      }
      let ts = 0;
      proc.onaudioprocess = (e) => {
        const x = e.inputBuffer.getChannelData(0);
        let pk = 0;
        for (let i = 0; i < x.length; i++) pk = Math.max(pk, Math.abs(x[i]));
        level = Math.max(pk, level * 0.85);
        if (!ws || ws.readyState !== 1) return;
        if (enc) {
          const data = Float32Array.from(x);
          enc.encode(new window.AudioData({ format: "f32", sampleRate: 48000, numberOfFrames: data.length, numberOfChannels: 1, timestamp: ts, data }));
          ts += Math.round(data.length / 48 * 1000);
        } else {
          const o = new Int16Array(x.length);
          for (let i = 0; i < x.length; i++) o[i] = Math.max(-32768, Math.min(32767, Math.round(x[i] * 32767)));
          ws.send(o.buffer);
        }
      };
      ws.send(JSON.stringify({ cmd: "start", codec: useOpus ? "opus" : "pcm" }));
    } catch (err) {
      status = "Microphone: " + err.message;
      cleanup();
    }
  }

  function stop(abort = false) {
    if (!talking) return;
    talking = false;
    try { proc && (proc.onaudioprocess = null); } catch (_) {}
    if (enc) { try { enc.flush().catch(() => {}); } catch (_) {} }
    try { ws && ws.readyState === 1 && ws.send(JSON.stringify({ cmd: abort ? "abort" : "stop" })); } catch (_) {}
    status = abort ? status : "Ending…";
    setTimeout(closeMic, 300);
  }

  function cleanup() {
    talking = false;
    closeMic();
    try { ws && ws.close(); } catch (_) {}
    ws = null;
  }

  const down = () => { if (latch) { talking ? stop() : start(); } else start(); };
  const up = () => { if (!latch) stop(); };
  onDestroy(() => { if (talking) stop(); cleanup(); });
</script>

<div class="rv">
  <button class="rig-btn wide tx-btn" class:txon={talking}
    on:mousedown={down} on:mouseup={up} on:mouseleave={up}
    on:touchstart|preventDefault={down} on:touchend|preventDefault={up}
    title="Voice from this browser's microphone ({hasOpus ? 'Opus' : 'PCM'})">🎙 {latch ? (talking ? "END" : "TALK") : "PTT (hold)"}</button>
  <label class="rv-lab"><input type="checkbox" bind:checked={latch} disabled={talking} /> latch</label>
  <div class="rv-meter"><div class="rv-fill" class:hot={level > 0.9} style="width:{Math.round(level * 100)}%"></div></div>
  {#if status}<span class="rv-status" class:air={talking}>{status}</span>{/if}
</div>

<style>
  .rv { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .rv-lab { font-size: 11px; color: #9fb3c8; display: flex; align-items: center; gap: 3px; }
  .rv-meter { width: 70px; height: 6px; border-radius: 3px; background: rgba(0, 0, 0, 0.5); overflow: hidden; }
  .rv-fill { height: 100%; background: #3fbf6f; }
  .rv-fill.hot { background: #e5484d; }
  .rv-status { font-size: 11px; color: #a3eced; }
  .rv-status.air { color: #ffb4a8; font-weight: 700; }
</style>
