<script>
  // SSTV transmit for the rig station (Desktop PhantomSDR+ with the
  // transceiver as the receiver), under the SSTV decoder window.
  // A picture (file), scaled to the mode's size (cover), an optional text
  // overlay (callsign), preview, then lib/tx/sstv.js -> the local rig server,
  // which keys PTT for the whole picture.
  import { onMount } from "svelte";
  import { SSTV_TX_MODES, sstvAudio } from "./tx/sstv.js";
  import { operator, useOperator, NO_CALL } from "./tx/operator.js";


  const LS = "rigSstvTx.";
  const load = (k, d) => { try { const v = localStorage.getItem(LS + k); return v === null ? d : JSON.parse(v); } catch (_) { return d; } };
  const save = (k, v) => { try { localStorage.setItem(LS + k, JSON.stringify(v)); } catch (_) {} };

  let mode = load("mode", "scottie1");
  // The picture's text: your own, or the callsign from Rig → Operator details.
  let overlay = load("overlay", "");
  $: if (!overlay && $operator.call) overlay = $operator.call;
  $: save("mode", mode); $: save("overlay", overlay);

  let img = null;       // HTMLImageElement of the chosen file
  let canvas;           // preview, at the mode's size
  let status = "";
  let transmitting = false;
  let endTimer = null;

  $: m = SSTV_TX_MODES[mode];
  $: secs = estSeconds(mode);
  function estSeconds(k) {
    const per = { robot36: 150, robot72: 300, martin1: 446.446, martin2: 226.798, scottie1: 428.22, scottie2: 277.69, scottieDX: 1050.3 }[k] || 400;
    return Math.round((610 + per * SSTV_TX_MODES[k].h) / 1000);
  }

  function draw() {
    if (!canvas || !m) return;
    canvas.width = m.w; canvas.height = m.h;
    const g = canvas.getContext("2d");
    g.fillStyle = "#203040"; g.fillRect(0, 0, m.w, m.h);
    if (img) {
      // Cover: fill the frame, crop what sticks out.
      const s = Math.max(m.w / img.width, m.h / img.height);
      const w = img.width * s, h = img.height * s;
      g.drawImage(img, (m.w - w) / 2, (m.h - h) / 2, w, h);
    } else {
      g.fillStyle = "#9fb3c8"; g.font = "16px sans-serif"; g.textAlign = "center";
      g.fillText("Choose a picture", m.w / 2, m.h / 2);
    }
    if (overlay.trim()) {
      const size = Math.round(m.h / 8);
      g.font = `bold ${size}px sans-serif`; g.textAlign = "left"; g.textBaseline = "top";
      g.lineWidth = Math.max(2, size / 8); g.strokeStyle = "#000"; g.fillStyle = "#fff";
      g.strokeText(overlay.trim(), 8, 6); g.fillText(overlay.trim(), 8, 6);
    }
  }
  $: (mode, overlay, img, canvas, draw());

  function pick(e) {
    const f = e.target.files && e.target.files[0];
    if (!f) return;
    const url = URL.createObjectURL(f);
    const im = new Image();
    im.onload = () => { img = im; status = `${f.name} ${im.width}×${im.height}`; };
    im.onerror = () => { status = "Not a picture"; };
    im.src = url;
  }

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  async function transmit() {
    if (transmitting || !canvas) return;
    if (!$operator.call) { status = NO_CALL; return; }
    draw();
    const rgba = canvas.getContext("2d").getImageData(0, 0, m.w, m.h).data;
    status = "Building the audio…";
    await new Promise((r) => setTimeout(r, 20));
    const samples = sstvAudio(rgba, mode, 12000);
    await post("dataMode", 1); // the rig in USB-D: audio from the USB codec
    const at = Date.now() + 300;
    const r = await fetch(`/rig/txplay?rate=12000&at=${at}`, {
      method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: samples.buffer,
    }).then((x) => x.json()).catch(() => ({}));
    if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; return; }
    transmitting = true;
    const total = Math.round(r.durMs / 1000);
    const t0 = Date.now();
    clearInterval(endTimer);
    endTimer = setInterval(() => {
      const left = total - Math.round((Date.now() - t0) / 1000);
      if (left <= 0) { clearInterval(endTimer); transmitting = false; status = `Sent ${m.name} (${total} s)`; return; }
      status = `TX ${m.name}: ${left} s left`;
    }, 500);
  }

  async function abort() {
    clearInterval(endTimer);
    await post("txHalt", 1);
    transmitting = false;
    status = "Aborted";
  }

  onMount(draw);
  onMount(() => useOperator());
</script>

<div class="sstvtx">
  <div class="row">
    <span class="lab">SSTV TX</span>
    <select class="in" bind:value={mode} disabled={transmitting}>
      {#each Object.entries(SSTV_TX_MODES) as [k, v]}
        <option value={k}>{v.name} ({estSeconds(k)} s)</option>
      {/each}
    </select>
    <label class="b file">Picture…<input type="file" accept="image/*" on:change={pick} hidden /></label>
    <span class="lab">Text</span>
    <input class="in" bind:value={overlay} on:keydown|stopPropagation placeholder="callsign" />
  </div>
  <div class="row top">
    <canvas bind:this={canvas} class="prev"></canvas>
    <div class="col">
      <button class="b tx" class:on={transmitting} disabled={transmitting} on:click={transmit}>TX picture ({secs} s)</button>
      <button class="b" on:click={abort}>Abort</button>
      <span class="status" class:txing={transmitting}>{status}</span>
    </div>
  </div>
</div>

<style>
  .sstvtx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .row.top { align-items: flex-start; }
  .col { display: flex; flex-direction: column; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .in { padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); cursor: pointer; }
  .b:disabled { opacity: 0.45; }
  .b.tx.on { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .prev { width: 240px; height: auto; border-radius: 4px; border: 1px solid #485566; image-rendering: auto; }
  .status { color: #a3eced; max-width: 220px; }
  .status.txing { color: #ffb4a8; font-weight: 700; }
</style>
