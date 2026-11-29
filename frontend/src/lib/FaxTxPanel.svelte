<script>
  // HF FAX transmit for the rig station (Desktop PhantomSDR+ with the
  // transceiver as the receiver), under the FAX window: a picture in grey,
  // 120 LPM / IOC 576 (1810 pixels a line), start tone, phasing, picture,
  // stop tone (lib/tx/fax.js).
  import { faxAudio, FAX_WIDTH } from "./tx/fax.js";

  let img = null;
  let canvas;
  let lines = 400;
  let status = "";
  let transmitting = false;
  let endTimer = null;

  $: seconds = Math.round(5 + 30 + lines * 0.5 + 5);

  function pick(e) {
    const f = e.target.files && e.target.files[0];
    if (!f) return;
    const im = new Image();
    im.onload = () => {
      img = im;
      // Keep the picture's proportions at 1810 pixels a line, 10 min at most.
      lines = Math.max(50, Math.min(1200, Math.round(im.height * FAX_WIDTH / im.width)));
      status = `${f.name} ${im.width}×${im.height}`;
    };
    im.src = URL.createObjectURL(f);
  }

  $: if (canvas && img) {
    canvas.width = 360; canvas.height = Math.round(360 * lines / FAX_WIDTH);
    const g = canvas.getContext("2d");
    g.filter = "grayscale(1)";
    g.drawImage(img, 0, 0, canvas.width, canvas.height);
  }

  const post = (key, value) => fetch("/rig/set", {
    method: "POST", headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ key, value }),
  }).then((r) => r.json()).catch(() => ({}));

  async function transmit() {
    if (!img || transmitting) return;
    status = "Building the audio…";
    await new Promise((r) => setTimeout(r, 20));
    const c = document.createElement("canvas");
    c.width = FAX_WIDTH; c.height = lines;
    const g = c.getContext("2d");
    g.drawImage(img, 0, 0, FAX_WIDTH, lines);
    const d = g.getImageData(0, 0, FAX_WIDTH, lines).data;
    const gray = new Uint8Array(FAX_WIDTH * lines);
    for (let i = 0; i < gray.length; i++) gray[i] = Math.round(0.299 * d[i * 4] + 0.587 * d[i * 4 + 1] + 0.114 * d[i * 4 + 2]);
    const samples = faxAudio(gray, FAX_WIDTH, lines);
    await post("dataMode", 1);
    const at = Date.now() + 300;
    const r = await fetch(`/rig/txplay?rate=12000&at=${at}`, {
      method: "POST", headers: { "Content-Type": "application/octet-stream" }, body: samples.buffer,
    }).then((x) => x.json()).catch(() => ({}));
    if (!r.ok) { status = `TX refused: ${r.error || "no answer"}`; return; }
    transmitting = true;
    const total = Math.round(r.durMs / 1000), t0 = Date.now();
    clearInterval(endTimer);
    endTimer = setInterval(() => {
      const left = total - Math.round((Date.now() - t0) / 1000);
      if (left <= 0) { clearInterval(endTimer); transmitting = false; status = `Sent (${total} s)`; return; }
      status = `TX FAX: ${left} s left`;
    }, 500);
  }

  async function abort() {
    clearInterval(endTimer);
    await post("txHalt", 1);
    transmitting = false;
    status = "Aborted";
  }
</script>

<div class="faxtx">
  <div class="row">
    <span class="lab">FAX TX (120 LPM, IOC 576)</span>
    <label class="b">Picture…<input type="file" accept="image/*" on:change={pick} hidden /></label>
    <span class="lab">Lines</span>
    <input class="in" type="number" min="50" max="1200" step="10" bind:value={lines} on:keydown|stopPropagation />
    <button class="b" class:on={transmitting} disabled={!img || transmitting} on:click={transmit}>TX picture ({Math.floor(seconds / 60)} min {seconds % 60} s)</button>
    <button class="b" on:click={abort}>Abort</button>
    <span class="status">{status}</span>
  </div>
  {#if img}<canvas bind:this={canvas} class="prev"></canvas>{/if}
</div>

<style>
  .faxtx { display: flex; flex-direction: column; gap: 6px; padding: 8px; margin-top: 8px; border-radius: 6px;
    background: rgba(10, 14, 20, 0.45); box-shadow: inset -1px 1px 2px rgba(0, 0, 0, 0.6); font-size: 12px; color: #d6dde6; }
  .row { display: flex; flex-wrap: wrap; align-items: center; gap: 6px; }
  .lab { color: #9fb3c8; white-space: nowrap; }
  .in { width: 64px; padding: 1px 5px; border-radius: 4px; color: #e6f0ff; background: rgba(0, 0, 0, 0.45); border: 1px solid #485566; }
  .b { padding: 2px 10px; border-radius: 4px; color: #d6dde6; background: linear-gradient(to bottom left, #3a4452, #232a33);
    border: 1px solid #485566; box-shadow: -1px 1px 2px rgba(0, 0, 0, 0.5); cursor: pointer; }
  .b:disabled { opacity: 0.45; }
  .b.on { color: #fff; background: linear-gradient(to bottom left, #f06a5a, #b3261e); border-color: #ff8a7a; }
  .prev { width: 360px; max-height: 300px; object-fit: contain; border: 1px solid #485566; border-radius: 4px; }
  .status { color: #a3eced; }
</style>
