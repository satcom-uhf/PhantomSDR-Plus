import SpectrumAudio from '../audio'
import { CLIENT_VERSION } from '../clientVersion'
import SpectrumWaterfall from '../waterfall'
import SpectrumEvents from '../events'
import initWrappers from './wrappers'
import Device from 'svelte-device-info'
import { withRx } from './rx'

let settings

const location = window.location
const baseUri = `${location.protocol.replace('http', 'ws')}//${location.host}`
// One set per receiver: built at load for this page's receiver, and again by
// rebuildForReceiver() when the page switches to another receiver of the
// station in place (main.js, lib/rxSwitch.js). Importers get live bindings,
// so the new page uses the new set.
export let waterfall, audio, events

function build () {
  waterfall = new SpectrumWaterfall(baseUri + withRx('/waterfall'))
  audio = new SpectrumAudio(baseUri + withRx('/audio?v=' + CLIENT_VERSION))
  events = new SpectrumEvents(baseUri + withRx('/events'))

  // This bundle is also what /mobile's "Mobile extended view" loads, so it runs
  // on handsets as well as desktops. Phones get the device's own sample rate,
  // with audio.js resampling the stream to match — see _wantsNativeContextRate()
  // for why that is worth doing there and not here. ?ctxrate= overrides either.
  try { audio.preferNativeContextRate = !!Device.isMobile } catch (e) {}

  // Expose live instances for browser-console debugging
  try {
    window.audio = audio
    window.waterfall = waterfall
    window.events = events
  } catch (e) {}
}
build()

/**
 * Another receiver of this station, opened in place: the page (App.svelte) has
 * already stopped the audio and the waterfall when it was taken down; the
 * events socket is closed here, and a new set is built for the receiver that
 * lib/rx.js now names.
 */
export function rebuildForReceiver () {
  try { events.stop() } catch (e) {}
  settings = undefined
  _initDone = false
  build()
}

let _initDone = false
export function markInitDone () { _initDone = true }

export function sendUserID (id) {
  if (!id) return
  ;[waterfall, events].forEach((s) => {
    try { s.setUserID(id) } catch (e) {}
  })
}

// Name/callsign for /users. Stored by audio.js, which also sends it when its
// socket opens, so calling this before init() is fine.
export function sendIdentity (name) {
  try { audio.setIdentity(name) } catch (e) {}
}

// The running decoder's label for /users ("" for none); same path as above.
export function sendDecoder (name) {
  try { audio.setDecoder(name) } catch (e) {}
}

// The WASM side (zstd, codecs) may be started only once. The receiver strips
// (lib/RxStrip.svelte) need it too and can mount before init() has run.
let _wrappersReady = null
export function wrappersReady () {
  if (!_wrappersReady) _wrappersReady = initWrappers()
  return _wrappersReady
}

export async function init (username) {
  await wrappersReady()
  await Promise.all([waterfall.init(), audio.init(), events.init()])
  settings = audio.settings
  // Send username immediately after sockets open, before server assigns a random key
  if (username) sendUserID(username)
  markInitDone()
}


export function frequencyToWaterfallOffset (frequency) {
  // FIX: settings is undefined until init() resolves; guard to prevent TypeError
  if (!settings) return 0
  const [waterfallL, waterfallR] = waterfall.getWaterfallRange()
  const frequencyOffset = (frequency - FFTOffsetToFrequency(waterfallL))
  return frequencyOffset / (((waterfallR - waterfallL) / settings.fft_result_size) * settings.total_bandwidth)
}
export function waterfallOffsetToFrequency (offset) {
  // FIX: settings is undefined until init() resolves; guard to prevent TypeError
  if (!settings) return 0
  const [waterfallL, waterfallR] = waterfall.getWaterfallRange()
  const frequencyOffset = offset * ((waterfallR - waterfallL) / settings.fft_result_size) * settings.total_bandwidth
  return frequencyOffset + FFTOffsetToFrequency(waterfallL)
}
export function frequencyToFFTOffset (frequency) {
  // FIX: settings is undefined until init() resolves; guard to prevent TypeError
  if (!settings) return 0
  const offset = (frequency - settings.basefreq) / settings.total_bandwidth
  return offset * settings.fft_result_size
}
export function FFTOffsetToFrequency (offset) {
  // FIX: settings is undefined until init() resolves; guard to prevent TypeError
  if (!settings) return 0
  const frequency = offset / settings.fft_result_size * settings.total_bandwidth
  return frequency + settings.basefreq
}
export function bandwidthToWaterfallOffset (bandwidth) {
  // FIX: settings is undefined until init() resolves; guard to prevent TypeError
  if (!settings) return 0
  const [waterfallL, waterfallR] = waterfall.getWaterfallRange()
  return bandwidth / settings.total_bandwidth * settings.fft_result_size / (waterfallR - waterfallL)
}
export function getMaximumBandwidth () {
  return audio.trueAudioSps
}

// ── Playback diagnostics on the console: ?diag=1 ──────────────────────────
// The mobile page shows these on screen; the desktop page has no room for
// them, so it logs one line every 10 s instead. Numbers in ms unless marked.
try {
  if (new URLSearchParams(window.location.search).has('diag')) {
    setInterval(() => {
      const d = audio.getPlaybackDiagnostics()
      if (!d || !d.link || !d.drain) return
      const r = (x) => (x === null || x === undefined) ? '…' : Math.round(x)
      console.log(
        `[diag] ${d.path} · latency ${r(d.latency.total * 1000)} (buf ${r(d.latency.buffered * 1000)})` +
        ` · jitter ${r(d.link.jitterMs)} worst ${r(d.link.jitterWorstMs)}` +
        ` · drift ${d.link.driftPpm === null ? '…' : d.link.driftPpm + ' ppm'}` +
        ` · cushion min/avg/max ${r(d.drain.cushionMinMs)}/${r(d.drain.cushionAvgMs)}/${r(d.drain.cushionMaxMs)}` +
        ` · drain ${d.drain.enabled ? d.drain.windowSec + 's' : 'OFF'} −${r(d.drain.trimmedMs)}/+${r(d.drain.filledMs)}` +
        (d.drain.floorMs !== undefined ? ` floor ${r(d.drain.floorMs)}${d.drain.trimming ? ' trimming' : ''}` : '') +
        // On the worklet path a gap is a worklet underrun, not a fallback restart.
        ` · gaps ${d.path === 'worklet' && d.stats ? (d.stats.underruns || 0) : d.fallbackRestarts} sheds ${d.path === 'worklet' && d.stats ? Math.round((d.stats.droppedFrames || 0) / (d.contextSampleRate || 12000) * 1000) + 'ms' : d.fallbackDrops}`
      )
    }, 10000)
  }
} catch (e) { /* no URL; no diagnostics */ }

// ── Receive diversity ──────────────────────────────────────────────────────
// Thin pass-throughs so the UI never has to reach into the audio instance.
// The wiring lives here rather than in SpectrumAudio's constructor so that
// mobile/backend.js, which builds its own SpectrumAudio, is unaffected.
export function startDiversity (endpoint, options) {
  return audio.startDiversity(endpoint, options)
}
export function stopDiversity () {
  return audio.stopDiversity()
}
export function getDiversityStatus () {
  return audio.getDiversityStatus()
}
export function setDiversityCalib (db) {
  return audio.setDiversityCalib(db)
}
export function isDiversityActive () {
  return audio.isDiversityActive()
}

export function getFFTOffsetView () {
  return waterfall.getWaterfallRange()
}
export function getFrequencyView () {
  return waterfall.getWaterfallRange().map(FFTOffsetToFrequency)
}
