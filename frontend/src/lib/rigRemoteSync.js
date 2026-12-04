// rigRemoteSync.js — keeps a rig-station page opened over the network (not
// inside the Desktop app) and the rig in step. Inside the app the controller
// does this through the page's catsync_* functions; a remote browser has no
// such channel, so the page does it itself over HTTP:
//   - the operator's tuning (frequency, mode) goes to the rig (/rig/set tune);
//   - the rig's own changes (its knob, another client) come to the page;
//   - a rig moved to another band: the page reloads on the new span.
// Someone who does not hold the rig only follows it (the page snaps back).

export function startRigRemoteSync() {
  let lastPage = null;
  let lastRig = null;
  let firstSpan = null;
  let busy = false;

  const pageNow = () => ({
    hz: Math.round(Number(window.catsync_getFrequency()) || 0),
    mode: String(window.catsync_getMode() || ""),
  });

  async function tick() {
    if (busy || !window.catsync_ready || typeof window.catsync_getFrequency !== "function") return;
    busy = true;
    try {
      const t = await (await fetch("/rig/tuning", { cache: "no-store" })).json();
      if (t.span) {
        if (!firstSpan) firstSpan = `${t.span.lo}-${t.span.hi}`;
        else if (firstSpan !== `${t.span.lo}-${t.span.hi}`) { location.replace("/"); return; }
      }
      const p = pageNow();
      const youHold = !t.operator || t.operator === t.you;
      if (lastPage && (p.hz !== lastPage.hz || p.mode !== lastPage.mode) && youHold) {
        // The operator tuned the page: the rig follows.
        if (p.hz && (p.hz !== t.hz || p.mode !== t.mode)) {
          await fetch("/rig/set", {
            method: "POST", headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ key: "tune", value: p.hz, mode: p.mode }),
          }).catch(() => {});
        }
        lastRig = { hz: p.hz, mode: p.mode };
      } else if (t.hz && !youHold && (p.hz !== t.hz || (t.mode && p.mode !== t.mode))) {
        // Someone else holds the rig: this page shows what the rig does.
        if (p.hz !== t.hz) window.catsync_setFrequency(t.hz);
        if (t.mode && p.mode !== t.mode) window.catsync_setMode(t.mode);
        lastRig = { hz: t.hz, mode: t.mode };
      } else if (t.hz && (!lastRig || t.hz !== lastRig.hz || t.mode !== lastRig.mode)) {
        // The rig moved (its own knob, another client): the page follows.
        if (p.hz !== t.hz) window.catsync_setFrequency(t.hz);
        if (t.mode && p.mode !== t.mode) window.catsync_setMode(t.mode);
        lastRig = { hz: t.hz, mode: t.mode };
      }
      lastPage = pageNow();
    } catch (_) {
      // a missed poll: next time
    } finally {
      busy = false;
    }
  }

  const timer = setInterval(tick, 400);
  return () => clearInterval(timer);
}
