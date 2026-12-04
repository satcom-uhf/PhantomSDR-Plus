// The operator (callsign, locator, name, QTH) for the rig station's
// transmitters, set once in Desktop PhantomSDR+'s Rig → Operator details and
// read here from the local server. Polled while any TX panel is open, so a
// change in the menu reaches an open page without a reload.
import { writable } from "svelte/store";

export const operator = writable({ call: "", grid: "", name: "", qth: "", loaded: false });
export const NO_CALL = "Set your callsign first: Rig → Operator details";

let timer = null;
let users = 0;

async function refresh() {
  try {
    const o = await (await fetch("/rig/operator", { cache: "no-store" })).json();
    operator.set({
      call: String(o.call || "").toUpperCase(),
      grid: String(o.grid || "").toUpperCase(),
      name: String(o.name || ""),
      qth: String(o.qth || ""),
      loaded: true,
    });
  } catch (_) { /* keep the last known */ }
}

/** Call from onMount; the returned function from onDestroy. */
export function useOperator() {
  if (users++ === 0) { refresh(); timer = setInterval(refresh, 4000); }
  return () => { if (--users === 0) { clearInterval(timer); timer = null; } };
}
