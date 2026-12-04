<script>
  // ActivityMarkers.svelte — SSB voice / CW / digital signals the server found
  // in the amateur bands (spectrumserver /activity.json, src/activity.cpp),
  // drawn along the TOP edge of the 2D or 3D spectrum. It is an absolute
  // overlay: the spectrum keeps its height. The slide switch in the top-left
  // corner turns the whole thing on and off (off by default, remembered per
  // browser).
  import { createEventDispatcher, onDestroy, onMount } from 'svelte'
  import { frequencyToWaterfallOffset, getFrequencyView, waterfall } from './backend'
  import { withRx } from './rx'

  const dispatch = createEventDispatcher()
  const POLL_MS = 2000
  const KIND = {
    ssb: { label: 'SSB', color: '#22e06a', name: 'SSB voice' },
    cw: { label: 'CW', color: '#ffd23f', name: 'CW' },
    dig: { label: 'DIG', color: '#e050ff', name: 'Digital' },
  }
  const MAX_SPAN_HZ = 3500000   // same limit as FrequencyMarkers.svelte
  const SWITCH_W = 78   // CSS px kept clear for the switch (the hover readout moves right of it)

  // Off until the visitor turns it on (remembered per browser).
  let enabled = false
  try { enabled = localStorage.getItem('activityMarkers') === 'true' } catch (e) {}
  let available = false     // the server answers /activity.json with markers
  let markers = []          // raw from the server
  let placed = []           // with left/width fractions and label visibility
  let box
  let timer = null
  let raf = 0
  let lastView = ''

  function toggle() {
    enabled = !enabled
    try { localStorage.setItem('activityMarkers', String(enabled)) } catch (e) {}
    if (enabled) poll(); else { markers = []; placed = [] }
    setInset()
  }

  // Move the 2D spectrum's hover frequency readout clear of the switch.
  function setInset() {
    try { waterfall.spectrumLabelInsetCss = available ? SWITCH_W : 0 } catch (e) {}
  }

  async function poll() {
    clearTimeout(timer)
    try {
      const r = await fetch(withRx('/activity.json'), { cache: 'no-store' })
      if (r.ok) {
        const j = await r.json()
        const was = available
        available = !j.disabled
        if (available !== was) setInset()
        if (enabled && available) { markers = Array.isArray(j.markers) ? j.markers : []; lastView = '' }
      } else if (r.status === 404) {
        available = false; setInset()   // an older server without the feature
      }
    } catch (e) { /* offline for a moment: keep what we have */ }
    if (enabled || !available) timer = setTimeout(poll, available ? POLL_MS : 30000)
  }

  function layout() {
    let fL, fR
    try { [fL, fR] = getFrequencyView() } catch (e) { return }
    const key = fL + ':' + fR + ':' + markers.length + ':' + (box ? box.clientWidth : 0)
    if (key === lastView) return
    lastView = key
    if (!enabled || !box || !(fR > fL)) { placed = []; return }
    // like every other marker (FrequencyMarkers.svelte): only at a span of
    // 3.5 MHz or less, where single stations can be told apart
    if (fR - fL > MAX_SPAN_HZ) { placed = []; return }
    const W = box.clientWidth || 1
    const out = []
    for (const m of markers) {
      if (m.hi < fL || m.lo > fR) continue
      const a = frequencyToWaterfallOffset(m.lo), b = frequencyToWaterfallOffset(m.hi)
      const left = Math.max(0, a), right = Math.min(1, b)
      out.push({ ...m, left, width: Math.max(right - left, 3 / W) })
    }
    out.sort((x, y) => x.left - y.left)
    // labels only where they fit (≈ 26 px each, none under the switch)
    // and not at all when zoomed far out, where whole bands are a few pixels
    let freeAt = SWITCH_W / W
    const roomy = fR - fL < 1.5e6
    for (const p of out) {
      const mid = p.left + p.width / 2
      p.showLabel = roomy && mid - 13 / W >= freeAt
      if (p.showLabel) freeAt = mid + 15 / W
    }
    placed = out
  }

  function frame() { layout(); raf = requestAnimationFrame(frame) }

  function tune(m) {
    dispatch('tune', { frequency: m.dial, modulation: m.m })
  }

  function title(m) {
    const k = KIND[m.k] || KIND.dig
    const ago = m.age > 2 ? `, heard ${m.age} s ago` : ''
    return `${k.name} ${(m.f / 1e3).toFixed(1)} kHz · ${m.snr} dB${ago} — click to tune ${m.m}`
  }

  onMount(() => { poll(); raf = requestAnimationFrame(frame) })
  onDestroy(() => {
    clearTimeout(timer); cancelAnimationFrame(raf)
    try { waterfall.spectrumLabelInsetCss = 0 } catch (e) {}
  })
</script>

{#if available}
  <div class="act-box" bind:this={box}>
    {#if enabled}
      {#each placed as m (m.k + m.f)}
        <button
          type="button"
          class="act-mark"
          style="left:{m.left * 100}%;width:{m.width * 100}%;--c:{(KIND[m.k] || KIND.dig).color};opacity:{Math.max(0.35, 1 - m.age / 75)}"
          title={title(m)}
          aria-label={title(m)}
          on:click|stopPropagation={() => tune(m)}
        >
          <span class="act-bar"></span>
          {#if m.showLabel}<span class="act-label">{(KIND[m.k] || KIND.dig).label}</span>{/if}
        </button>
      {/each}
    {/if}
    <button
      type="button"
      class="act-switch"
      role="switch"
      aria-checked={enabled}
      aria-label="Activity markers: SSB voice, CW and digital signals"
      title="Activity markers — green SSB voice, yellow CW, magenta digital. Click a marker to tune."
      on:click|stopPropagation={toggle}
    >
      <span class="act-track" class:on={enabled}><span class="act-knob"></span></span>
      <span class="act-text">Activity</span>
    </button>
  </div>
{/if}

<style>
  .act-box {
    position: absolute; left: 0; right: 0; top: 0; height: 26px;
    pointer-events: none; z-index: 30;
  }
  .act-mark {
    position: absolute; top: 0; height: 22px; min-width: 3px; padding: 0; margin: 0;
    background: transparent; border: 0; cursor: pointer; pointer-events: auto;
    transform: translateZ(0);
  }
  .act-bar {
    position: absolute; left: 0; right: 0; top: 0; height: 4px;
    background: var(--c); border-radius: 0 0 2px 2px;
    box-shadow: 0 0 4px var(--c);
  }
  .act-label {
    position: absolute; top: 5px; left: 50%; transform: translateX(-50%);
    font: 600 9px/11px system-ui, sans-serif; letter-spacing: 0.3px;
    color: var(--c); background: rgba(0, 0, 0, 0.6); padding: 0 3px; border-radius: 2px;
    white-space: nowrap;
  }
  .act-mark:hover .act-bar { height: 6px; }
  .act-mark:hover .act-label { background: rgba(0, 0, 0, 0.85); }
  .act-switch {
    position: absolute; left: 4px; top: 4px; display: flex; align-items: center; gap: 4px;
    padding: 2px 5px 2px 3px; border: 0; border-radius: 9px; cursor: pointer;
    background: rgba(0, 0, 0, 0.55); pointer-events: auto;
  }
  .act-track {
    position: relative; width: 24px; height: 12px; border-radius: 6px;
    background: #555; transition: background 0.15s;
  }
  .act-track.on { background: #22a85a; }
  .act-knob {
    position: absolute; top: 1px; left: 1px; width: 10px; height: 10px; border-radius: 50%;
    background: #eee; transition: left 0.15s;
  }
  .act-track.on .act-knob { left: 13px; }
  .act-text { font: 600 9px/12px system-ui, sans-serif; color: #ddd; letter-spacing: 0.3px; }
  .act-switch:focus-visible { outline: 2px solid #ffd23f; }
</style>
