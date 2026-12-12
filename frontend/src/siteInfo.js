// Site information for the receiver this page belongs to.
//
// The build-time site_information.json describes the default receiver. A page
// opened on another one (?rx=, see lib/rx.js) overlays that receiver's own
// copy, which main.js / mobile/main.js fetch BEFORE they import the app — so
// every module reading these values at load time (band buttons, VFO start,
// the users list address, the region filter) already sees the right receiver.
import buildTime from '../site_information.json'

function readRuntime () {
  try {
    return window.__PHANTOM_SITE_INFO__ || {}
  } catch (e) {
    return {}
  }
}

// One object for the whole session: a receiver switch without a page reload
// (reloadSiteInfo) refills it in place, so a module that kept a reference to
// it reads the new receiver's values.
export const siteInfo = {}

// A typed "http://" in front of an address the file then prefixes again — an
// older add-receiver.sh wrote exactly that — leaves "http://http://host:port/…",
// and every fetch or link built from it fails (the receiver picker then shows
// no buttons at all). Collapse a repeated scheme to its last one, for every
// address in the file, before anything reads it.
function fill () {
  for (const k of Object.keys(siteInfo)) delete siteInfo[k]
  Object.assign(siteInfo, buildTime, readRuntime())
  for (const [key, value] of Object.entries(siteInfo)) {
    if (typeof value === 'string') {
      siteInfo[key] = value.replace(/^\s*(?:https?:\/\/\s*)+(https?:\/\/)/i, '$1')
    }
  }
}
export default siteInfo

// Live bindings: reloadSiteInfo() assigns them again for another receiver.
export let siteSysop,
  siteSysopEmailAddress,
  siteInformation,
  siteGridSquare,
  siteCity,
  siteHardware,
  siteSoftware,
  siteReceiver,
  siteReceiverURL,
  siteAntenna,
  siteAntennaURL,
  siteNote,
  siteIP,
  siteStats,
  siteSDRBaseFrequency,
  siteSDRBandwidth,
  siteRegion,
  siteChatEnabled,
  siteRade,
  siteDrm,
  siteRelay, siteCallsign

function derive () {
  siteSysop = siteInfo.siteSysop
  siteSysopEmailAddress = siteInfo.siteSysopEmailAddress
  siteInformation = siteInfo.siteInformation
  siteGridSquare = siteInfo.siteGridSquare
  siteCity = siteInfo.siteCity
  siteHardware = siteInfo.siteHardware
  siteSoftware = siteInfo.siteSoftware
  siteReceiver = siteInfo.siteReceiver
  siteReceiverURL = siteInfo.siteReceiverURL
  siteAntenna = siteInfo.siteAntenna
  siteAntennaURL = siteInfo.siteAntennaURL
  siteNote = siteInfo.siteNote
  siteIP = siteInfo.siteIP
  siteStats = siteInfo.siteStats
  siteSDRBaseFrequency = siteInfo.siteSDRBaseFrequency
  siteSDRBandwidth = siteInfo.siteSDRBandwidth
  siteRegion = siteInfo.siteRegion
  siteChatEnabled = siteInfo.siteChatEnabled
  siteRade = siteInfo.siteRade
  siteDrm = siteInfo.siteDrm
  siteRelay = siteInfo.siteRelay
  siteCallsign = String(siteInfo.siteCallsign || '').trim().toUpperCase() || callsignOf(siteSysop)
}

// The callsign alone, for links that search by callsign (PSK Reporter's FT8 /
// FT4 / JS8 maps, the WSPRnet log). siteSysop is free text: the station wizard
// writes "Name, CALL" when the sysop gives a name, and a name must never reach
// those searches. An explicit "siteCallsign" in site_information.json wins;
// otherwise the first word of siteSysop that looks like a callsign (letters and
// digits with a digit inside, optional /P-style parts); otherwise the part after
// the last comma.
const CALL_RE = /(?:^|[^A-Z0-9/])((?:[A-Z0-9]{1,4}\/)?[A-Z0-9]{0,3}[0-9][A-Z0-9]{0,3}[A-Z](?:\/[A-Z0-9]{1,4})?)(?![A-Z0-9/])/i
export function callsignOf (text) {
  const t = String(text || '').trim()
  const m = t.match(CALL_RE)
  if (m) return m[1].toUpperCase()
  const parts = t.split(',')
  return parts[parts.length - 1].trim()
}

/**
 * Re-read the site information after window.__PHANTOM_SITE_INFO__ changed (a
 * switch to another receiver of this station without a page reload, main.js).
 */
export function reloadSiteInfo () {
  fill()
  derive()
}

reloadSiteInfo()
