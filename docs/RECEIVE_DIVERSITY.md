# PhantomSDR-Plus — Receive Diversity

> **On a station set up with the station questions (`configure-station.sh`)** the WebSDR relay listens only inside the computer, on `PORT_RELAY` (9013), and the page reaches it as `/relay` on the public port through `proxy.py` — there is no relay port to forward, and the frontend needs no rebuild for it. On a station set up before the wizard, the port settings below apply as written.

Combine your receiver with a **second receiver somewhere else** and listen to whichever of the two currently has the better signal. When one site drops into a fade, the other usually has not, and you keep copy through it.

The second receiver can be another PhantomSDR-Plus, a KiwiSDR, an UberSDR or a WebSDR. For the first three, everything runs in the browser: no server changes, no configuration files, nothing to install, and no special access to the other receiver. A WebSDR is the exception and needs one small piece of software on your own server — see [Using a WebSDR](#using-a-websdr) below.

---

## What it does, and what it does not

Diversity here means **selection**: at any moment you are listening to one site or the other, with a short crossfade when it switches. It is not a phased array and it does not add the two signals together.

**Even voice loudness.** The page matches the two sites so that a switch does not make the voice jump. The background noise is matched all the time; at each switch, the site taking over also starts at the voice loudness of the one it replaces, then eases back to its own level over several seconds. So the stronger site still ends up louder, as it should, but when QSB reverses the two sites there is no sudden step. To hear the old behaviour for comparison, open the page with `?divmatch=off` added to its address and start diversity again.

So what you gain is **continuity, not raw signal strength**:

- On a stable path where one receiver is simply better, you will hear that receiver and gain nothing. This is normal.
- On a fluttery path with deep QSB, fades at two distant sites are largely uncorrelated. Site A drops out for three seconds, site B does not, and the audio carries on. Expect *"I stopped losing words"*, not *"S3 became S7"*.
- The second win is often **local noise and QRM**. Two sites have different neighbours, different power lines and different broadcast splatter. On a noisy band this can matter more than the fading.

There is a cost: you listen **one to three seconds behind real time**, because the earlier stream has to be delayed to match the later one. That is irrelevant for listening and decoding, and unhelpful if you are trying to work a station.

> [!NOTE]
> The digital decoders (FT8, JS8, WSPR, RADE and the rest) deliberately keep using your **local** receiver, not the combined audio. Those modes integrate coherently across a whole transmission slot, and switching sites in the middle of a slot is a phase discontinuity that can cost you the very decode diversity was meant to save. Diversity serves the speaker; the decoders keep the continuous local stream.

---

## Quick start

1. Open the **Receive Diversity** panel — it sits just below the decoder windows, collapsed, showing `Receive Diversity — off`. Click it to expand.
2. Choose what the second receiver is: **PhantomSDR+**, **KiwiSDR**, **UberSDR** or **WebSDR**.
3. Type its address — or pick one you have saved — and press **Start**.
4. Tune your own receiver normally. The second receiver **follows automatically** — frequency, mode and passband — every time you retune.

That is the whole setup. There is nothing to configure on the other receiver, and no separate tuning control: it always tracks you.

### Addresses

| Second receiver | What to type | Notes |
|---|---|---|
| PhantomSDR+ | `host:9000` | The receiver's normal port |
| KiwiSDR | `host:8073` | The KiwiSDR's own port |
| UberSDR | `host` | Its **normal web port**, not 8073 |
| WebSDR | `host:8901` | The site's own port. Needs the relay — see below |

A bare hostname, an `http://` URL or a full `ws://` URL are all accepted. If the other receiver is served over HTTPS, type the hostname and it will use a secure connection.

If **your own page** is opened over https://, the browser does not let it open plain `ws://` connections, so partners that offer only http — most PhantomSDR+ stations and every KiwiSDR — are reached through your station's relay instead (the relay is described under *Using a WebSDR* below). The panel does this by itself; the relay only has to be running. See [Secure Access — https://](HTTPS.md).

### Saved receivers

Every address you connect to is remembered, in a list of its own for each receiver type — a KiwiSDR address is never a useful suggestion when the selector says WebSDR. The lists live in your own browser: they are not sent anywhere, and every listener has their own.

The **☰** button beside the address box opens the list.

- **Names.** Any entry can be given a name — `Twente` reads better than `websdr.ewi.utwente.nl:8901`. Named entries appear in green above their address, and the name shows beside the address in the drop-down as you type. An entry is identified by its address, so naming one never puts the same station in the list twice. While diversity is running, the receiver it is running against shows its name **bold and slowly blinking**, so the list also says which one you are actually hearing.
- **add** enters a receiver by hand, without connecting to it first. **✎** corrects a name and address in place, **✕** removes one entry, and **clear all** empties the list for the type on screen. Enter saves, Escape cancels.
- **🌍** opens that receiver's own web page in a new tab. The address stored is the one the software dials, so it is turned back into a browsable one first — `ws://` becomes `http://`, and the `/audio`, `/ws` or KiwiSDR `/kiwi/…/SND` path each kind of receiver needs is trimmed away, since the site's own page is at the root. It is a real link, so a middle click or a long press behaves as usual.
- **The order is yours.** Move a row with **▲▼**, or drag it and drop it where it belongs. That is the order in which the drop-down offers the addresses.
- **⭳ export and ⭱ import.** The lists are held in the browser's own storage, which is thrown away when you clear the site's data — this is what protects against that. Export writes all four lists, names included, to a JSON file you can keep or carry to another browser or machine. Import reads it back and asks whether to **merge** it with what is saved or **replace** everything.
- **▦ QR.** Draws every list as a QR code on the screen, for carrying it to a phone — see "On a phone" below. A list too large to scan falls back to the text beside it, which can be copied and pasted anywhere.

There is no limit on how many receivers you keep.

### On a phone

The `/mobile` page has the same feature in a **Div** tab, beside Audio, Bands, Marks, Users and Chat: the receiver type, the address, Start and Stop, the saved receivers as a tap-to-pick list, the live figures and the SNR trim. Each row also carries the **🌍** link to that receiver's own page. The second receiver follows the phone's tuning by itself, exactly as on the desktop page. What it leaves out is the editing — renaming, reordering, deleting — which stays on the desktop page, where there is room for it.

The saved list belongs to one browser, so a phone starts with an empty one however many receivers are saved on the desktop. That is what the QR code is for: press **☰** then **▦ QR** on the desktop, scan the code with the phone's camera, and paste the text into **Import** on the Div tab. It asks whether to merge or replace, and Export on the phone sends a list back the other way.

---

## Using a WebSDR

A WebSDR — the software written by Pieter-Tjerk de Boer, PA3FWM, that runs at Twente and several hundred other sites — can be used as the second receiver, but not directly from the browser.

So the connection is made by a small program on your own server instead, `websdr_relay.py`. Your browser talks to the relay, and the relay talks to the WebSDR.

### Installing the relay

The four distribution installers offer it as an optional step. To add it to an existing installation:

```
cd ~/PhantomSDR-Plus
./setup_websdr_relay.sh
```

On a station set up with the station questions (`configure-station.sh`) it sees that the station sits behind the proxy: the relay then listens on this computer only and is reached as `/relay` on your public address, so it asks no port. On an older station it asks for one. Either way it takes your callsign and site address from `frontend/site_information.json` and offers to install a systemd service so the relay starts at boot. Settings live in `websdr_relay.json` and can be changed at any time. Answering yes to the relay question in `bash configure-station.sh` installs and starts it as well.

**Router port.** Behind the proxy there is none to open: the page reaches the relay as `/relay` through the address listeners already use, over http and https alike. The other three receiver types do not need the relay — except from a page served over https, where it also carries http-only PhantomSDR+ and KiwiSDR partners (see above).

If the admin panel is installed, its dashboard shows a **WebSDR Diversity Relay** card with the relay's state, the port, how many sessions are running and to which sites. Above it, a **Receive Diversity** card lists every listener who is combining your receiver with another one — of any type, not only WebSDR — with the receiver, their name and city, frequency and mode, and the partner's type and address.

### Being a good guest

The relay connects to other people's receivers from your server rather than from each listener's own address, so it is built to behave:

- **A cap of ten concurrent sessions to any one WebSDR**, and sixty overall. This is what stops a busy day at your site from looking like an attack on someone else's.
- **A `User-Agent` naming your station and its operator**, so an operator who would rather not be used this way knows exactly who to write to. Please fill it in honestly.
- **Only tuning commands are forwarded.** The connection cannot be used to send anything else.
- **Private, loopback and carrier-NAT addresses are refused**, so a visitor cannot aim the relay at something inside your machine or your LAN.

### What is different about a WebSDR

- **Many sites cover a few narrow slices of spectrum**, not a continuous range — a 256 kHz window on 40 m, for example. Diversity engages only inside them, and the panel reads the site's own band list to know where those are.
- **The audio sample rate varies** with the filter width and sits further from nominal than the other receiver types, so alignment can take a little longer.
- **CW is not adjusted** for WebSDR's convention, which places the passband entirely below the carrier. SSB and AM are correct.

---

## Reading the panel

Once running, the panel shows a small table:

| Row | Meaning |
|---|---|
| **link** | The connection to the second receiver. `ready` is what you want. A failure shows the server's own error text and the WebSocket close code |
| **aligned** | The measured delay between the two streams once they are locked together, or `searching` |
| **corr** | How strongly the two streams correlate. Only meaningful once aligned |
| **remote audio** | Decoded audio arriving from the second receiver. `none` in amber means nothing is being decoded |
| **SNR local / remote** | The two signal-to-noise estimates being compared |
| **switches** | How many times it has changed site |

Beside the title, one word tells you where you stand:

| | |
|---|---|
| `off` (grey) | not running |
| **`Please wait…`** (amber) | connecting, or connected and still aligning |
| **`Ready`** (green) | linked, locked and following the better site |
| the receiver's own error (red) | it has failed and will not recover on its own |

The distinction between amber and red is the one that saves time: amber means keep waiting, red means stop waiting and read the message.

The coloured dot adds which site you are actually hearing — green for your own receiver, cyan for the remote.

`Ready (unaligned)` (green, too) means it is already choosing between the sites while the alignment search goes on — see the next section.

### Alignment takes about 15 seconds

This is normal and worth expecting. The two streams are aligned by correlating their **audio envelopes**, and that needs a window of audio to work with. The search runs in two stages: a narrow ±1.5 second search can start once about 9 seconds of audio has been gathered, and a second, independent measurement five seconds later has to **agree** with the first before the alignment is trusted. When the two sites are further apart in time than that — a second or two of extra buffering somewhere along the path — the full ±4 second search takes over at about 14 seconds and confirmation follows at 19.

---

## Remote SNR trim

This slider biases the choice between the two sites. It is added to the remote receiver's measured SNR before the comparison — positive favours the remote, negative favours your own. It changes **nothing else**: not the audio level, not the combining, only which site wins.

**How to set it:**

1. Tune both receivers to a signal that is reliably present, and wait for `aligned`.
2. Watch the two SNR figures for half a minute. Note the typical gap.
3. Use the extremes as a listening test: **+15** forces the remote site live, **−15** forces your own. Listen to each for a few seconds. This is the only way to hear one site in isolation.
4. If the remote reads, say, 5 dB lower but sounds just as good, set **+5**. You are making the two readings agree when the two sites sound equal.
5. Watch the **switches** counter over ten minutes of listening. Constant flipping means the trim is too close to a tie; never switching even when your own receiver audibly fades means it is too far the other way.

Starting points: **0** for another PhantomSDR-Plus, which uses an identical audio path and is comparable by construction; a small **positive** value for a KiwiSDR or UberSDR.

> [!TIP]
> If you need more than about ±8 dB, stop trimming. At that point the honest explanation is usually that one receiver really is worse for that path, and biasing past a real difference just means listening to the weaker site.

The setting applies immediately and is remembered in your browser.

---

## Choosing a second receiver

**Distance matters.** Fades decorrelate with distance — a few hundred kilometres on HF is a good target. Two receivers in the same city fade together and buy you nothing. Too far apart and the second receiver may not hear your signal at all.

**Both must actually hear the signal.** This is the requirement no software can work around. If the second receiver cannot hear what you are listening to, the correlation stays low and it will refuse to lock — deliberately, because a wrong alignment sounds worse than no diversity at all.

**Coverage.** A second PhantomSDR-Plus or a KiwiSDR announces the frequency range it covers, and the panel warns you if you tune outside it. A WebSDR announces its bands, which are often narrow slices rather than a continuous range. UberSDR does not announce coverage, so there the refusal to lock is your only signal.

> [!IMPORTANT]
> Public receivers are run by volunteers and have a limited number of listener slots. A diversity session occupies one of them for as long as it runs, just as a human listener would. Please be considerate about leaving one connected indefinitely, and ask the operator if you intend to use their receiver heavily.

---

## Troubleshooting

**`link` never leaves `connecting`, or cycles connect/close** The address or port is probably wrong. Check the table above — in particular, UberSDR uses its normal web port, not 8073. The panel shows the WebSocket close code, and the browser console (F12) shows the underlying error.

**`link` shows an error with text after it** That text comes from the other receiver. It is usually specific: a refused session, a full server, or a receiver that does not accept outside clients.

**KiwiSDR refuses the connection** Some KiwiSDRs require a password, and on an UberSDR the KiwiSDR-compatible endpoint is switched off by default. For an UberSDR, use the **UberSDR** source type instead — that path is always available.

**WebSDR: `the WebSDR relay is not reachable`** The relay is not running, or your browser cannot reach it. On a station set up with the station questions it is reached as `/relay` on the page's own address: open `http://<hostname>:<public port>/relay/status`, or `https://<hostname>/relay/status`, in the same browser. If nothing answers, the relay is not running — see `sudo systemctl status phantomsdr-websdr-relay`, or install it with `bash setup_websdr_relay.sh`. On an older station the relay has a port of its own and must be reachable at the **same hostname the receiver page is served from**, because the browser connects to it directly: open `http://<that hostname>:<relay port>/status`. If it answers on your LAN but not from outside, the port is not forwarded on the router.

**WebSDR: an error mentioning a refused connection** That site has locked things down further than the standard `Origin` check, or its operator has blocked this station.

**`link` is `ready` but `remote audio` shows `none`** Audio is not being decoded. Reload the page; if it persists, the browser console will show which decoder failed.

**Audio arrives but it never aligns** The two receivers are not hearing the same thing. Try a strong broadcast station, or a band where both sites have good propagation. A quiet band with only noise at both ends will never correlate — and should not.

**It switches back and forth constantly** The two sites are too close in SNR. Adjust the trim slightly so one is consistently preferred.

**It never uses the second receiver** Check `remote audio` is climbing and that the SNR figures look sensible. If the remote reads much lower than it sounds, that is what the trim is for.

---

## Limitations

- **Not coherent.** No phasing, no nulling, no direction finding. Cancelling a noise source needs two antennas on one clock at one site; this is a different technique for a different problem.
- **One to three seconds of delay**, unavoidably.
- **Two receivers only.**
- **Mono.** If your receiver is in a stereo mode such as C-QUAM, the audio passes through untouched and diversity does not engage.
- **Alignment needs signal.** Under about 10 dB SNR at one of the two sites, expect it to sit at `searching`.
- **A WebSDR needs the relay** on your own server; the proxy carries it on the public port, so nothing more is opened on the router. The other three receiver types do not need it.
