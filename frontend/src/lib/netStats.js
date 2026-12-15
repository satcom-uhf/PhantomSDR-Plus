// Bytes received on the page's audio and waterfall sockets. audio.js and
// waterfall.js count into it on every receiver page, so the public page needs
// this file too; the rig station's connection box (LinkStats.svelte) shows
// the totals. Only counts; reads nothing.
export const netStats = { audio: 0, waterfall: 0 }
export function countBytes (kind, data) {
  if (data && typeof data.byteLength === 'number') netStats[kind] += data.byteLength
  else if (typeof data === 'string') netStats[kind] += data.length
}
