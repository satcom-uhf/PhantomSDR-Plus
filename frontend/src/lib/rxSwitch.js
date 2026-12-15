// Switching to another receiver of this station without reloading the page.
//
// A receiver button, a receiver strip click (RxStrip.svelte) and a frequency
// outside this receiver (App.svelte switchToReceiverFor) used to load the other
// receiver's page. Now main.js takes the page down, changes the address, loads
// that receiver's site information and starts the page again, while the audio
// keeps running (audio.js hands its AudioContext over), so no "Tap to enable
// audio" is needed, also in Chrome.
//
// A normal page load is still used when:
//   - main.js did not register (the /mobile page, the Desktop app's own copy),
//   - the page said no (a Rigstation: its page talks to the radio),
//   - the address is on another site (a receiver on another machine),
//   - ?rxswitch=reload was given (kept for the tab, to compare the two),
//   - SAFETY_RELOAD_AFTER in-place switches were made (a fresh page now and
//     then, so nothing can pile up over a long session).

const SAFETY_RELOAD_AFTER = 20
const OPT_OUT_KEY = 'phantom.rxswitch'

let switcher = null // main.js: async (url) => void, replaces the page
let beforeSwitch = null // App.svelte: stops what must not outlive the page
let allowed = true // App.svelte: false on a Rigstation
let switches = 0

try {
  const q = new URLSearchParams(window.location.search).get('rxswitch')
  if (q === 'reload') sessionStorage.setItem(OPT_OUT_KEY, 'reload')
  else if (q === 'inplace') sessionStorage.removeItem(OPT_OUT_KEY)
} catch (e) {}

/** main.js: the function that switches the page in place. */
export function registerSwitcher (fn) {
  switcher = fn
}

/** App.svelte: run fn just before the page is taken down for a switch. */
export function onBeforeRxSwitch (fn) {
  beforeSwitch = fn
  return () => {
    if (beforeSwitch === fn) beforeSwitch = null
  }
}

/** App.svelte: whether this page may switch in place at all. */
export function allowInPlaceSwitch (yes) {
  allowed = !!yes
}

/** Why going to `url` needs a page load, or "" when it can be done in place. */
export function whyNotInPlace (url) {
  if (!switcher) return 'this page cannot switch in place (/mobile or Desktop copy)'
  if (!allowed) return 'Rigstation page'
  if (switches >= SAFETY_RELOAD_AFTER) return `safety reload after ${SAFETY_RELOAD_AFTER} switches`
  try {
    if (sessionStorage.getItem(OPT_OUT_KEY) === 'reload') return '?rxswitch=reload is set for this tab'
  } catch (e) {}
  if (typeof navigator !== 'undefined' && /Electron\//.test(navigator.userAgent)) return 'Desktop app'
  let u
  try {
    u = new URL(url, window.location.href)
  } catch (e) {
    return 'bad address'
  }
  if (u.origin !== window.location.origin) return `another site (${u.origin}, this page ${window.location.origin})`
  if (u.pathname !== window.location.pathname) return `another page path (${u.pathname}, this page ${window.location.pathname})`
  // Only a receiver of this station's proxy (?rx= in the address). A page
  // opened without ?rx= is on the default receiver.
  const to = u.searchParams.get('rx')
  const from = new URLSearchParams(window.location.search).get('rx')
  if (!to) return 'the address names no receiver (?rx=)'
  if (to === from) return 'same receiver'
  return ''
}

/** True when going to `url` can be done without a page load. */
export function canSwitchInPlace (url) {
  return whyNotInPlace(url) === ''
}

/** Go to another receiver's page: in place when possible, else a page load. */
export function goToReceiver (url) {
  const why = whyNotInPlace(url)
  if (why) {
    console.info('[rxSwitch] page load:', why)
    window.location.href = url
    return
  }
  console.info('[rxSwitch] in place:', url)
  switches++
  try {
    if (beforeSwitch) beforeSwitch()
  } catch (e) {
    console.warn('[rxSwitch] before-switch step failed', e)
  }
  Promise.resolve()
    .then(() => switcher(url, true))
    .catch((e) => {
      console.warn('[rxSwitch] in-place switch failed, loading the page', e)
      window.location.href = url
    })
}

/**
 * A click on a receiver link (<a href>): switch in place and keep the browser
 * from following the link; a middle/ctrl/shift click still opens a new tab.
 */
export function receiverLinkClick (e, url) {
  if (e.defaultPrevented || e.button !== 0 || e.metaKey || e.ctrlKey || e.shiftKey || e.altKey) return
  const why = whyNotInPlace(url)
  if (why) {
    console.info('[rxSwitch] page load:', why)
    return
  }
  e.preventDefault()
  goToReceiver(url)
}
