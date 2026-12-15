# PhantomSDR-Plus User Guide

Welcome to PhantomSDR-Plus! This guide will help you get the most out of your WebSDR listening experience.

---

## Table of Contents

1. [Introduction](#introduction)
2. [Getting Started](#getting-started)
3. [Interface Overview](#interface-overview)
4. [Basic Operations](#basic-operations)
5. [Advanced Features](#advanced-features)
6. [Demodulation Modes](#demodulation-modes)
7. [Digital Decoders](#digital-decoders)
8. [Keyboard Shortcuts](#keyboard-shortcuts)
9. [Bookmarks](#bookmarks)
10. [Mobile Usage](#mobile-usage)
11. [Troubleshooting](#troubleshooting)

---

## Introduction

### What is PhantomSDR-Plus?

PhantomSDR-Plus is a web-based Software Defined Radio (SDR) that allows you to listen to radio signals over the internet. No special software or hardware is required on your end—just a modern web browser!

### What Can You Listen To?

Depending on the WebSDR's configuration, you can tune into:

- **Amateur Radio**: Ham radio operators worldwide
- **Broadcast Stations**: AM/FM radio, shortwave broadcasting
- **Aviation**: Air traffic control, aircraft communications
- **Marine**: Ship-to-shore, maritime weather
- **Weather Satellites**: NOAA, METEOR-M
- **Digital Modes**: FT8, JS8, RTTY, PSK31, and more
- **Utility Stations**: Time signals, military, government

### System Requirements

- **Browser**: Chrome/Edge (recommended), Firefox, Safari
- **Connection**: Broadband internet (1+ Mbps recommended)
- **Audio**: Working speakers or headphones
- **Optional**: Mouse with scroll wheel for easier tuning

---

## Getting Started

### 1. Access the WebSDR

Open your browser and navigate to the WebSDR URL provided by the operator.

Example: `http://websdr.example.com:9000`

### 2. Initial Page Load

When the page loads, you'll see:
- A colorful waterfall display showing radio activity
- Control panel with frequency display and buttons
- S-meter showing signal strength
- User count indicator

### 3. Start Listening

1. **Click on a signal** in the waterfall display
2. **Audio will automatically start** playing
3. **Adjust volume** using your browser's volume control or the on-screen slider
4. **Fine-tune frequency** by clicking precisely on the signal

---

## Interface Overview

### Main Components

```
┌──────────────────────────────────────────────────────────────────────────┐
│  WebSDR <callsign>, located in <QTH>              ⚙ [ Analog S-Meter ▾ ] │
│  email · Keyboard Shortcuts · Users · Stats · Other servers 1 2 3        │
│  Frequency Search: MW SW EiBi HamDash PSK Reporter WSPRnet               │
│  Callsign Search                                                         │
│                        [ Open Additional Info ]                          │
├──────────────────────────────────────────────────────────────────────────┤
│                     Spectrum  +  Waterfall                               │
│                     band-plan strip along the bottom                     │
├───────────────────────┬────────────────────────────┬─────────────────────┤
│ Audio & Buffer        │   Frequency  │  S-Meter    │ Waterfall Controls  │
│   volume · SQ · zoom  │   7,120.00   │  dBm dBμV   │   Min · Max · zoom  │
│ AGC Auto Fast Med Slow│   band · VFO │  SNR · NF   │   colour-map strip  │
│   Compressor Equalizer├────────────────────────────┤ Zoom In Out Max Min │
│ Filters               │  Fine Tuning (kHz)         │ Waterfall Spectrum  │
│   NR NB NS AN CTCSS   │  VFO A · Modes · Bands     │ Auto Adj. Height    │
│ Modes  RADE-v2U       │           · IF Filters     │ [ profile ▾ ]       │
│   RADE-v1L RADE-v1U   │  Wheel Tuning Steps        │ [ Bookmarks ]       │
│   USB LSB CW AM QUAM  │  Decoders                  │                     │
│   FM IQ               │   FT8 FT4 FT2 JS8 CW WSPR  │                     │
│ Band selector         │   FAX SSTV NAVTEX RTTY ... │                     │
└───────────────────────┴────────────────────────────┴─────────────────────┘
```

The three panels below the waterfall scroll as one page; on a narrow window they stack instead of sitting side by side. **RADE-v2U**, **RADE-v1L** and **RADE-v1U** sit on the *Modes* heading line itself, to its right.

In a browser window 640 to 1379 px wide the whole desktop page is shown as on a wide screen, scaled down to fit (about 92 % at 1280 px, 73 % at 1024 px, 50 % at 700 px); only narrower windows stack the panels. The /mobile page is unchanged.

### 1. Waterfall Display

The waterfall is a visual representation of radio signals:

- **Horizontal axis**: Frequency
- **Vertical axis**: Time (scrolls downward)
- **Colors**: Signal strength
  - **Dark blue/black**: No signal (noise floor)
  - **Green/yellow**: Weak to moderate signals
  - **Orange/red**: Strong signals
  - **White**: Very strong signals

### 2. Frequency Display

Shows the currently tuned frequency in various formats:
- **MHz**: 7.100.000 MHz (HF bands)
- **kHz**: 14200 kHz
- **Hz**: 145500000 Hz (VHF/UHF)

### 3. S-Meter (analog or digital)

Displays signal strength:
- **S1-S9**: Standard signal strength scale
- **+dB**: Signals above S9 (e.g., S9+20dB)
- **Analog or Digital**: Depending on configuration

### 4. Mode Buttons

Select demodulation mode:
- **AM**: Amplitude Modulation
- **FM**: Frequency Modulation
- **USB**: Upper Sideband
- **LSB**: Lower Sideband
- **CW**: Morse Code (Continuous Wave)
- **WBFM**: Wideband FM (broadcast)
- **QUAM**: C-QUAM AM stereo — the label turns green when a stereo pilot is detected
- **IQ**: raw I/Q — 12 kHz of the band as it arrives, for recording or for another program (see the IQ section below)

Next to the **Modes** heading sit the **RADE-v2U**, **RADE-v1L** and **RADE-v1U** buttons, which start RADE digital voice in one press — see [Digital Decoders](#digital-decoders). **RADE-v2U** starts RADE V2, always on USB; **RADE-v1L** and **RADE-v1U** start RADE v1.

### 5. Control Panel

Additional controls:
- **AGC**: Automatic Gain Control
- **NR**: Noise Reduction (spectral)
- **NB**: Noise Blanker (impulse)
- **NS**: Background Noise Suppression
- **AN**: Auto Notch
- **CTCSS**: Sub-audible tone squelch (FM). Pressing it opens a small window beside the button with *Any tone* and the 49 standard subtones (67.0–254.1 Hz); pick one and the button shows it (for example *88.5*, or *ANY*), and the audio then passes only while that tone is received. The window's *Heard:* line shows the tone the receiver hears on the channel right now and how strong it is, so an unknown repeater tone can be read off. While CTCSS is on, FM audio plays 0.4 s behind the receiver, so the squelch is already open when a station's first words arrive; with *Any tone* the start can still be clipped slightly, so pick the exact tone where you can. Press the button again to switch CTCSS off; Escape or a click outside closes the window without changing anything. Bookmarks keep the chosen tone.
- **SQL**: Squelch
- **AI**: AI noise reduction (voice modes)
- **Zoom**: Waterfall zoom level
- **Wheel Tuning Steps**: step size used by the mouse wheel, from 10 Hz to 12.5 kHz (12.5 kHz is the VHF/UHF channel spacing)
- **Decoders**: one-touch buttons that start and stop each decoder

### 6. Band Plan Overlay

Colored bars showing frequency allocations:
- Different colors for different services
- Helps identify what's allowed on each frequency

---

## Basic Operations

### Tuning to a Frequency

#### Method 1: Click on Waterfall

1. Click directly on a signal in the waterfall
2. The receiver will tune to that frequency
3. Audio will begin playing

#### Method 2: Type Frequency

1. Click anywhere in the black frequency / S-meter box — anywhere except on a digit, and except on the analog meter, whose click switches its style
2. A number pad opens; type the frequency on its keys or on the keyboard (`.` or `,` for the decimal point)
3. Press **kHz** or **MHz** to tune — the key you press sets the unit; on the keyboard, Enter means kHz and `M` means MHz

**C** clears the entry, **⌫** deletes the last digit, and Escape or a click outside closes the pad without tuning. In the extended mobile view, tapping the frequency field itself brings up the phone's own number keyboard.

Examples:
- `7100` + **kHz** → 7.100 MHz
- `14.2` + **MHz** → 14.200 MHz
- `145.5` + **MHz** → 145.500 MHz

**A typed frequency brings its band.** The receiver goes to the band you typed into the way its band button would: the waterfall zooms to the whole band, brightness and contrast take that band's settings, and the mode follows the band plan — but you stay exactly on the frequency you typed. Outside every defined band only the frequency changes. If the station has another receiver that covers the frequency — `145.5` **MHz** typed on an HF receiver, say — that receiver's page opens instead, already tuned and framed the same way (see *Choosing a receiver* below).

#### Method 3: Mouse on the Digits

1. Hover over a digit of the frequency display — it lights up
2. Scroll up or **left-click** to raise that digit by one; scroll down or **right-click** to lower it
3. The step is the digit's own place value — 1 kHz on the kHz digit, 100 Hz on the first decimal — and a digit that passes 9 carries into the one to its left
4. Anywhere else in the black frequency box — the band name, the mode line, the clock — the wheel tunes by the tuning step (**Shift** 1 kHz, **Alt** 10 kHz); only the analog S-meter is left out, so the wheel over it scrolls the page

#### Method 4: Step Buttons

1. Use the **▲** and **▼** buttons next to frequency
2. Step size varies by mode:
   - **AM/FM**: 1 kHz steps
   - **SSB**: 100 Hz steps
   - **CW**: 10 Hz steps

#### Method 5: Band Buttons

A band button frames its band — the waterfall zooms to the whole band and brightness and contrast take that band's settings — and tunes to the last frequency you used in that band, however you got there (a click on the waterfall, the digits, a bookmark, a chat link…). The first time, it goes to the band's default frequency. A second click on the band button that is already active (highlighted) forgets the remembered frequency and goes to the band's default. The memory is kept in your browser, so it survives a reload, and it is yours alone.

### Scanner

The scanner walks the receiver across a range of channels and stops on the first one carrying a signal. It sits on the **Fine Tuning (kHz)** row, hard right:

```
7 152.0   ◀  ■  ▶  ⊘   30 dB · 4 ▾
```

| Control | What it does |
|---------|--------------|
| **◀ ▶** | Scan down / up. While parked on a signal, an arrow resumes the scan. |
| **■** | Stop. |
| **⊘** | Lock this channel out of the scan — for a birdie or a permanent carrier. |
| **30 dB · 4 ▾** | The threshold, with the level being measured right now beside it. Opens the settings. |

The text to the left shows what the scanner is doing: `Scanner` when idle, the frequency it has reached while scanning, `◉ 3s` while counting down to resume,
`◉ 30·22s` while the channel is still busy, `◉ hold` when it will stay put.

**Settings**

- **Range** — *Scan Band* sweeps the band the scan starts in; *Scan Visible*
sweeps exactly what the waterfall shows, and follows it if you zoom or drag.
- **Scan** — *Every channel* tunes and listens to every channel in turn;
  *Skip empty* reads the spectrum and jumps straight to the signals.
- **Stop at** — how far above the band noise floor a channel must be to stop the
scan, in dB. The floor is tracked continuously, so one setting works by day and by night. An empty channel does not read 0 dB — watch the live figure on the button for a moment and set the threshold above it.
- **Resume after** — how long a channel must stay quiet before the scan moves on.
Pauses in speech do not restart it. *Hold* stays until you press a button.
- **Max stay** — moves on after this long even if the signal is still there, so a
permanent carrier cannot hold the scan for ever.

The step follows the mode — 1 kHz in SSB, 0.1 kHz in CW, 5 kHz in AM, 9 or 10 kHz on medium wave and 9 kHz on long wave — and stops land on the channel grid. The scan stays inside its range and inside what the receiver can tune; at an edge it wraps round and carries on.

Settings and the locked-out channels are remembered in your browser.


### Selecting Demodulation Mode

Choose the appropriate mode for the signal:

**For Voice Communications:**
- **AM**: Aviation, broadcast AM, some amateur
- **FM**: VHF/UHF repeaters, FM broadcast
- **USB**: HF ham radio (20m, 17m, 15m, 12m, 10m)
- **LSB**: HF ham radio (160m, 80m, 40m, 30m)

**For Data/Digital:**
- **USB**: Most digital modes (FT8, PSK31, RTTY)
- **LSB**: Some digital modes on lower HF bands

**For Morse Code:**
- **CW**: Telegraph/Morse code signals

### Adjusting Volume

- **On-screen slider**: Drag the volume slider. 0 % is silence; below 50 % the level falls smoothly with fine steps, and from 50 % up each step is 0.4 dB. The page remembers where you left the slider, on the desktop page and on /mobile; on a first visit it starts where the sysop set it (50 % unless set otherwise).
- **Browser volume**: Use browser's media controls
- **System volume**: Adjust your computer's volume
- **Keyboard**: Use + and - keys (if supported)

### Using the S-Meter

The S-meter shows signal strength:

- **S0-S3**: Very weak signal, difficult to copy
- **S4-S6**: Weak to fair signal
- **S7-S9**: Good to strong signal
- **S9+**: Extremely strong signal

**Tip**: For best audio, tune to signals showing S7 or higher.

**Changing the meter face**: on the analog (needle) meter, click the meter itself — or focus it and press Enter or Space — to cycle through three backgrounds: dark brushed metal, a light pale-grey face, and a warm vintage amber face. Your browser remembers the choice, so it is still there after a refresh or a restart. It is per browser and per address, so opening the receiver by hostname and by IP gives two separate settings, and a private window always starts from the site default. In the light theme (see *Light theme*) the meter shows its light face; each theme keeps its own face, so a click there changes only the light-theme face.

**Above 30 MHz** the meter follows the VHF standard of IARU Region 1: S9 is −93 dBm there instead of −73 dBm on HF, still six dB per S-unit. The needle and the bar switch by themselves with the tuned frequency; the dBm and dBµV figures are always the measured level. Some stations also set their VHF/UHF receivers to rest at **0 on an empty channel**, like a VHF/UHF transceiver's meter: above 60 MHz the needle and the bar then come up only when a signal stands out of the noise. The dBm, dBµV, SNR and NF figures always show the real values.

### Signal strength plot

**Video** under **Recording Options** records the spectrum and the waterfall together with the audio (**Area** chooses a part of them to record). A bar at the bottom of the picture shows the frequency, mode and time, and the tuned frequency is marked with the same yellow lines as the tuner on screen: dotted yellow lines at the frequency and at the passband edges, and the bracket across the top of the waterfall.

Under **Recording Options**, the **Plotter** button next to Audio, Video and Area draws the S-meter's reading as a running graph — handy for watching fading, comparing two antennas or stations, or seeing when a band opens. Each click goes **Off → Fast → Medium → Slow**: the plot shows the last 10, 30 or 60 seconds, the newest reading at the right, and your browser remembers the choice. It plots the same dBm figure as the digital S-meter, 20 times a second; the left scale is in S-units (the VHF scale above 30 MHz) and the right one in dBm, and the range follows the signal by itself. The top line shows the reading now and the peak (**pk**) of the shown span, also drawn as a dashed red line; a yellow line with the new frequency marks every retune. In the top right corner **❚❚** pauses the plot (**▶** carries on) and **PNG** saves it as a picture, `PhantomSDR_signal_<UTC>_<kHz>kHz.png`. Off, it costs nothing.

### Choosing a receiver

Some stations run more than one receiver — for example one for HF and one for the 2 m band. They show a line *Receivers:* in the page header with one button per receiver; the one you are on is shown in yellow. Pressing another button opens that receiver's page, with its own waterfall, bands, chat and listener list. On the /mobile page the same buttons sit in the top bar. A station with a single receiver shows no such line.

**No page reload.** Switching to another receiver — its button, a click on its Show All strip, or a frequency only it covers — happens in the same page, in a fraction of a second: the page stays where it was on the screen, the audio carries on without asking for a click, and the address changes, so the browser's Back and Forward buttons switch receivers too. The /mobile page and the Desktop app still load the page again. If you prefer that everywhere, open the page with `?rxswitch=reload` added to the address; `?rxswitch=inplace` brings the quick switch back.

**Show All.** A **Show All** checkbox follows the receiver buttons. Tick it and every other receiver of the station appears under your waterfall — its spectrum and waterfall, with its own markers and frequency scale and the newest line at the top. Hover over it to read a frequency and the nearest marker; click to open that receiver there, in the same tab: on a marker in the marker's mode, elsewhere in the mode the band plan gives. The checkbox is remembered in your browser and is off until you tick it, because each strip is one more waterfall stream (about 10 KB/s).

**The view you left is kept.** When you leave a receiver's page, its zoom, brightness, contrast, mode and frequency are remembered. Its strip on the other page then shows that same part of the band, with a small green ▼ where you were tuned; the button in the strip's header shows that range and **Full span** — press it for the receiver's whole range, and **Last view** to come back. Click a frequency inside that view and the receiver reopens on it, with the same zoom, levels and mode, instead of its whole range.

**Choosing a band on the strip.** When the other receiver covers more than one band — the HF receiver seen from the 2 m page — the strip's header has a dropdown in place of that button: **Last view**, **Full span** and each band of that receiver, the same bands its band buttons show. Pick a band and the strip shows it as that band button does, edge to edge with the band's brightness and contrast; a click on the strip then opens that receiver framed on the band, tuned where you clicked. Your choice is remembered in your browser, separately for each receiver. A receiver with a single band, such as 2 m, keeps the button.

**The right receiver by itself.** A frequency that this receiver does not cover but another of the station's receivers does — typed, from a link, a bookmark, a DX spot, a chat message or another listener's label — opens that receiver's page, tuned there. The mouse wheel and the digit steps never switch receivers, and neither does a transceiver connected over CAT.

### EiBi schedule

The **EiBi** button in the Frequency Search row, after **SW**, opens a window that searches the EiBi schedule: the worldwide list of long wave, medium wave and shortwave broadcasts and utility stations kept by Eike Bierwirth ([eibispace.de](http://www.eibispace.de/dx/)), the database shortwave.live is built on. The station keeps it up to date by itself.

**Searching.** Set any of the filters; the list follows as you change them.

- **Station**: type part of a name; names are suggested as you type.
- **Language**, **Target area**, **Station country**, **Transmitter in**: pick from the lists.
- **Band**: long wave, medium wave, all of shortwave, one broadcast band from 120 m to 11 m, or VLF/LF.
- **Frequency (kHz, ±2)**: everything within 2 kHz of it; **dial** fills in the frequency you are tuned to.
- **Time (UTC)**: *Any time*, *On air now*, or *On air at* a time you type (**now** fills in the current UTC time).
- **Today only** hides what is not scheduled for today's weekday or date. **Receivable here** hides frequencies this receiver does not cover.

Stations on the air right now are shown in green. Click a column header to sort by it, and hover over a row to see all its details: transmitter site, the dates it is valid, when it was last logged. **Reset** clears the filters. The window remembers your filters in your browser.

**Tuning.** Click a row. The receiver tunes the station in the mode of the **Mode** column: AM for broadcasting, USB or LSB for utility voice (Volmet, coast stations, navies), CW for Morse stations. A mode in amber (FAX, HFDL, DRM, NAVTEX, RTTY-WX and CW) also starts its decoder, the same way a decoder marker on the waterfall does; a CW row opens the CW decoder. The waterfall zooms to 100 kHz around the station, and a red marker with the station's name in yellow shows what you are listening to; it goes away when you tune more than 200 Hz from it. A station outside this receiver's range opens the receiver that covers it, when the station has one. The row you clicked turns red in the list for as long as you stay on that station.

**Show on waterfall** puts the results on the waterfall as markers with a thin green frame and green text (when zoomed in, like the other markers). They stay after the window closes, until you untick the box or reload the page. Clicking one tunes it like a row, and its row turns red in the list.

**Hide HFCC markers** hides the yellow markers that come from the HFCC broadcast schedule, so that only the EiBi ones show. Your own markers and the decoder markers stay. The setting is kept after the window closes and remembered in your browser; untick it to bring them back.

The window opens in the middle of the screen and can be dragged by its title. **Esc**, **✕**, the **EiBi** button or a click anywhere outside it closes it.

> The mode of each row is worked out from what EiBi writes about the station, so a few may be wrong. The yellow markers on the waterfall come from a separate list (HFCC); this window can hide them but never changes them.

---

## Advanced Features

### Auto Gain Control (AGC)

AGC keeps the audio at a steady level. The four buttons work like the AGC switch on a transceiver: all four give the same loudness, and they differ only in how quickly the gain comes back up when a signal gets weaker or stops.

- **Auto**: the receiver's own AGC, tuned separately for SSB, AM and C-QUAM. This is the default.
- **Fast**: no hang; the gain recovers in about 0.3 s. The noise comes up between words, and rapid fading is followed closely. Good for CW and for picking a weak station out between strong ones.
- **Medium**: holds for 0.25 s, then recovers in about 1.2 s. A good everyday setting for SSB.
- **Slow**: holds for 1 s, then recovers in about 3 s. The background stays down between words and between overs; a weak station right after a strong one sounds quieter for a few seconds.

**In AM and QUAM** the AGC follows the station's carrier rather than the audio, as an AM receiver does: the gain stays put in the pauses of a programme, so the noise does not swell up between words, and the station keeps its own dynamics. Here the buttons set how quickly the gain recovers after a fade: Fast 0.1 s, Auto and Medium 0.3 s, Slow 1 s. Between stations — an empty channel, or a distant carrier buried in the noise — you hear a weak, steady hiss about 10–14 dB under the stations, and stepping from channel to channel glides like an analog radio, without gaps. **In FM** the gain is fixed and the level is set by the deviation: a loud talker sounds louder than a quiet one and nothing pumps in the pauses; with no signal you hear the usual FM noise until the squelch closes.

**While a decoder is open** the AGC is held on Slow, whichever button is selected: the decoder hears the same audio as you and needs a steady gain. A small **Slow (decoder)** note appears next to the AGC heading, and your own choice returns as soon as the last decoder is closed.

**Recommendation**: Start with "Fast" for AM, "Slow" for SSB.

### The four noise controls

NR, NB, NS and AN are separate on/off buttons that each attack a different kind of noise. They are independent — switching one on does not switch on another — and they can be combined freely.

None of them reach the decoders: FT8, CW, WSPR, SSTV, FAX, NAVTEX, RTTY/PSK31/Olivia/Packet/APRS and the QRSS grabber all read the audio *before* these filters, so you can set them purely by ear without affecting what decodes. See the
[Decoder manual](DECODERS.md#14-general-tips).

### Noise Reduction (NR)

Spectral noise reduction. It estimates the noise level in each part of the audio spectrum and turns those parts down, leaving what stands above the noise alone.

**Use when**: You hear steady hiss or white noise behind the signal.

Steady tones — a CW note, a carrier — are recognised as signal and protected, so NR does not eat a CW signal the way a naive filter would. Typical effect is a 10–12 dB drop in the noise between speech. The speech itself loses well under 1 dB on strong signals and a few dB on very weak ones, which still come through more clearly than without NR.

### Noise Blanker (NB)

Removes impulse noise: clicks, pops, static crashes, ignition and power-line noise. It watches the audio envelope and silences only the samples that spike far above it — about a millisecond per crash, ramped in and out so the blanking does not itself click.

**Use when**: You hear clicks or crashes from power lines, motors, thunderstorms
or vehicle ignition.

The 50 Hz and 60 Hz mains hum notches follow this button.

### Background Noise Suppression (NS)

Measures the band's own noise floor over several seconds and applies a fixed cut to whatever sits at that floor, deeper at high audio frequencies than low. Where NR reacts moment to moment, NS is a slow, steady hand: it lowers the band hiss without changing how the signal itself sounds.

**Use when**: The band is quiet but hissy and you want the noise pushed down
without the "underwater" quality of aggressive NR.

Active in USB, LSB and AM only — CW, FM and digital modes are left untouched. It re-measures the floor whenever you retune or change mode, and settles within a few seconds.

### Auto Notch (AN)

Automatically finds and removes steady interfering tones — heterodynes, carriers, birdies — without you having to place a notch by hand. It adapts continuously, so several tones can be removed at once and a drifting one stays notched.

**Use when**: You hear a whistle or tone on top of the signal you want.

Bypassed in CW, where the wanted signal *is* a steady tone.

**Delay note**: NR and NS each add about 40 ms of audio delay while switched on
(both together, about 80 ms). NB and AN add none. This affects listening only, never the decoders.

### Auto Squelch (SQL)

Mutes audio when no signal is present:

- **Off**: Always playing (hear static)
- **Auto**: Automatically sets threshold
- **Manual**: Adjust threshold manually

**Use when**: Monitoring a frequency for activity.

**In FM the squelch switches on by itself.** Picking FM lights SQ with the threshold 2 dB above the channel's noise, as SQ does when you press it on an empty channel. If a station is already on frequency, SQ stays open until the channel goes quiet, then sets the threshold, so nothing you are hearing is cut off. Another mode switches it off again, unless you pressed SQ or moved its slider in the meantime. The simplified /mobile page does the same; with no waterfall there, it tells an empty channel by the FM hiss it hears.

While SQ is off, the threshold number beside the slider is shown in grey.

### AI Noise Reduction (AI)

The **AI** button, with a strength slider beside it, sits in the Audio & Buffer panel right under SQ. On the /mobile page it is in the Audio tab, under Squelch. It removes band noise from speech with RNNoise, a small neural network trained on voice.

Everything happens in your own browser: nothing is sent to an outside server, there is no account, and the receiver does no extra work.

- **On/off**: Click **AI**; the button turns blue. The first click downloads the module (about 1.3 MB), and the button pulses while it loads.
- **Strength**: The slider sets how strongly it works while someone is talking — lower values keep more of the original sound. The top of the scale is deliberately softer than a full cut, so that speech is not damaged even at 100%, which still cleans more than 50% does. Between words it works harder on its own, so the hiss drops further there. The default is 50%. You can set it while AI is off.
- **Status label**: The AI label under the frequency display lights cyan while AI is working, and shows half-dimmed when AI is on but the current mode is not a voice mode.

**Use when**: Listening to SSB or AM voice on a noisy band. The hiss between words typically drops by about 10 dB at the default 50%, and more at 100%, up to about 20 dB, while the speech keeps its level.

Voice modes only — USB, LSB, AM and SAM. In CW, FM, the data modes and C-QUAM the audio passes through untouched, because the network treats a CW tone or music as noise. Like the four noise controls, it never reaches the decoders. On weak stations (below about +6 dB SNR) it measures the signal-to-noise ratio itself and smooths its decisions more, so speech does not take on the bubbling, "watery" sound this kind of filter can give; strong stations are processed exactly as before. If a very weak signal still sounds processed, lower the slider. It adds about 50 ms of audio delay.

### Audio Buffer and Delay

Audio reaches the browser in small packets, 35 ms each on a typical receiver, and the browser keeps a little of it in hand so that a packet arriving late does not cause a gap. That reserve is the **buffer**, and it is most of the delay between the receiver and your loudspeaker.

- **Desktop**: in the Audio & Buffer panel, the button with the network icon moves the buffer one step up per click (it turns green above the lowest step), and the slider beside it picks a step from 1 to 6 directly. The lowest step suits a wired connection; phones start on step 2.
- **/mobile**: the **BUF** button and the **Buffer** slider in the Audio tab do the same.

If the audio breaks up, move the buffer one step higher. On a phone over home Wi-Fi the delay from the receiver to the loudspeaker is typically about 100–150 ms; the network between you and the receiver adds to it.

### Your name or callsign

Next to **Open Additional Info** there is a box for your name or callsign: up to 10 characters and no spaces, as on a WebSDR. Type it and press **Save** (or Enter); **Edit** changes it later. Your browser remembers it, also when you switch to the station's other receivers. Leave it blank and you stay anonymous: *anonymous* plus a number in the chat, and only your location everywhere else. On a phone the same box sits above the frequency display.

Your name appears in the **Users** window, on your chat lines and on the label the other listeners see under their waterfall — your name followed by your location, for example `SV1BTL-Athens`. Your own position is the yellow ★ with your name beside it. Hover over another listener's label to see the frequency and mode they are tuned to; click it to tune there.

As on a WebSDR, no listener's IP address is shown to the others — neither in the Users window nor in the User Statistics, which count visitors by an anonymous code.

The Users window also shows which decoder each listener is running — FT8, CW, DRM, HFDL and so on — as a small green tag after the mode, and the User Statistics have a **Decoder Popularity** panel: how many sessions ran each decoder. In the Users window opened from the receiver page, **Tune** beside a listener puts you on what they hear: the same frequency and mode, their filter bandwidth and their decoder — started for you, or yours stopped when they run none. The band is then framed as **To Band** does: the waterfall shows the whole band they are in, with that band's brightness, contrast and tuning step.

### Light theme

The **☀️** button right after **Open Additional Info** switches the page to a light theme; on the light page it shows a moon and switches back. The panels, buttons, decoder windows and pop-up windows turn light grey, in the greys of the analog S-meter's light face — and the meter itself takes that face. The displays stay dark on purpose, like the displays of a real receiver: the waterfall and spectrum, the frequency box, the decoders' text windows, the DX Cluster and the EiBi table. The station's background picture stays too. Dark is the default; your browser remembers your choice.

### Band propagation

Under **Open Additional Info**, next to *Current band propagation and statistics:*, the **🌐 Propagation** button opens a page with the band conditions for this receiver's own location. It grades every band from 160 m to 6 m as Good, Fair, Poor or Closed for five distances (up to 300 km, 300–1000 km, 1000–2000 km, 2000–3000 km and DX beyond 3000 km). The grades come from the live measurements of the nearest ionosondes (foF2 and MUF), the position of the sun, and the solar and geomagnetic data (solar flux, Kp, X-rays, solar wind). The map is a globe centred on the station: drag to spin it, right-drag (or Ctrl + drag) to tilt it, and **2D / 3D** switches to a flat map. Its **band reach** rings show, for every open band, a dashed ring where its skip zone ends and a solid ring at its farthest reach; the legend under the map lists each band's span, and clicking a band shows its own open area, shaded by Good / Fair / Poor. The globe also shows the MUF and foF2 contours, day and night with the greyline, and every ionosonde reporting now, worldwide — bright for the ones used here. The layer switches in its corner turn each of these on or off. The rings follow the ionosphere direction by direction — where the path reflects, the sun there, the auroral oval — so a band usually reaches further one way than another; the table above is the view straight overhead. The globe needs a browser with WebGL2. The page refreshes itself every 10 minutes. It is an estimate for paths from this receiver, not a record of what is being heard.

### Chat

When the operator has enabled the chat, it has its own panel on the desktop page and a **Chat** tab on /mobile. Type your message and send it: it goes out under the name in your name box (see above), or as *anonymous* plus a number.

To answer a particular message, click **↪ Reply** next to its time. A line above the input box shows who and what you are answering; type and send as usual, or press ✕ or Esc to cancel. The answer appears indented under the message it answers, with a short quote line. A reply to a reply joins the same thread. The server keeps the last 20 messages; when the original has already dropped out of that history, a reply shows only the name and time it answers.

A frequency in a message is a link: click it to tune there, in the mode given with it. The band is framed as **To Band** does — the waterfall shows the whole band, with that band's brightness and contrast — and the band button lights up.

### Zoom Function

Magnifies the waterfall display:

The **Zoom** slider has 20 steps, shown as ×1 to ×20 (the step, not a magnification). ×1 shows the whole receiver; each step narrows the view around the dial by the same factor, so the zoom grows evenly, down to a few kHz at ×20. The button next to the slider goes one step further each click and returns to ×1 after ×20.

**Use when**: You need to see signals more clearly or tune precisely.

**To Band** shows the whole band of the frequency you are on, with 5 kHz to spare at each edge. The Zoom slider moves with it to the band's view, so the next move of the slider zooms on from the band instead of from the whole receiver. The band buttons move the slider the same way. **In** and **Out** move it one step, **Max** puts it at ×20 and **Min** at ×1, so the slider always shows how far you are zoomed. Zooming with the mouse wheel (or a pinch on a phone) moves it too, to the nearest step.

### Auto Adj. (waterfall)

The **Auto Adj.** switch under Waterfall Controls sets the waterfall's brightness and contrast for you. It measures the noise floor across the visible span and turns it into an even, dark background — also where the noise differs from one part of the span to another — and stretches everything above it, so that weak signals stand out and the strongest reach the top colours. It works the same with every colour map. The spectrum trace above the waterfall follows it too, as the 3D view does; its heights are then the adjusted levels rather than dB, so its dB scale is hidden while Auto Adj. is on. While it is on, the Min and Max sliders are locked and show the measured noise floor and peak; switching it off returns them to the band's own settings. SERVICES, HF FAX and NAVTEX switch Auto Adj. on when they start and off when they stop or another decoder is chosen; meanwhile the switch still works by hand.

### 3D spectrum

The **3D** button next to **Reverse** under Waterfall Controls turns the spectrum into a relief of the last few seconds: frequency across, time going back into the screen, signal strength as height. It uses the same colours, brightness (Min), contrast (Max) and Auto Adj. as the waterfall, and follows zoom and drag like the flat spectrum. Click on it to tune, drag to move along the band and turn the mouse wheel to zoom, exactly as on the flat spectrum. The relief narrows towards the back like a table seen at an angle, and the further back a row is, the lower its peaks. A click on an older row tunes to that row's frequency, and the frequency shown under the mouse then also gives the row's age (for example 7.074.000 · −6 s). The **⚙** button opens two sliders: **Angle** (how steeply the floor climbs towards the back) and **Depth** (how strongly the relief narrows and its rows get lower towards the back); **Reset** returns to the defaults, and your setting is remembered in your browser. The marks on the left show how many seconds back a row is, those on the right how many dB above the Min level a peak reaches (they are hidden while Auto Adj. is on). **✕ 2D**, or the 3D button again, returns to the flat spectrum, and your choice is remembered in your browser. The view needs WebGL2, which every current browser offers; without it the button does not appear. A video recording made while it is open records the 3D view in place of the flat spectrum. The 3D view is adapted from PhantomSDR-ORSAT by F1NSK.

**Cursor line.** Wherever the mouse is over the spectrum, the waterfall or the 3D view, a dashed yellow line marks that frequency on both the spectrum and the waterfall, and the spectrum shows it in MHz.

### Activity markers

The receiver itself looks for SSB voice, CW and digital signals in the amateur bands, and the page marks them along the top of the spectrum, 2D and 3D: **green** for SSB, **yellow** for CW, **magenta** for digital. Each bar spans its signal, carries a label where there is room and fades as it ages. Turn them on with the small slide switch in the top-left corner of the spectrum; they stay off until you do, and your choice is remembered in your browser. Like the other markers they appear at a span of 3.5 MHz or less. Click a marker to tune to it, in the dial and mode (USB, LSB or CW) the receiver worked out.

The markers come from the waterfall spectrum the receiver already computes: no audio is decoded. Signals under about 10 dB SNR (weak SSB apart), anything wider than one channel and a steady carrier that never breaks for 10 minutes are left out. Wide digital modes such as RADE can show as SSB.

> **For the station operator:** the markers are on by default for the amateur bands inside the receiver's coverage (on 2 m: 144.0–144.4 MHz). To switch them off, or to choose the bands, add an `[activity]` section to the receiver's `config*.toml` — `enabled = false`, or `bands = ["7000000-7200000", "14000000-14350000"]` — and restart the receiver. A station that has not been updated simply hides the switch. It can also be switched per receiver in the admin panel: **Receivers → ✎ CHANGE SETTINGS → ACTIVITY MARKERS**.

### Audio analyser

The **📊 Show** button in the Spectrogram section opens the audio analyser under the waterfall; **📊 Hide** closes it. It shows the audio you hear, after demodulation, as a spectrum with a dB grid and a yellow peak-hold line. **Gain** raises or lowers the trace and **Color** picks its colours. The spectrum is drawn in relief, lit from the upper right. In the Rainbow colours each bar is coloured by how far it stands above the noise at its frequency — dark blue for the noise, also in speech pauses when the AGC lifts it, then blue, cyan, yellow, orange and red for ever stronger signals — while its height still reads on the dB scale. Like the main spectrum, the analyser and its reports are drawn on black, with grey grid lines.

- **Frequency axis.** It follows the mode: 0–4.5 kHz in SSB, 0–2 kHz in CW, 0–5.5 kHz in AM and FM. In LSB it is reversed (high tones on the left), so it reads in the same direction as the RF spectrum. A cyan line marks the dial frequency (in CW, the 600 Hz note), and under the mouse the analyser shows both the audio frequency and the RF frequency in kHz.
- **Bandwidth markers.** Coloured markers show the recommended widths for the mode — SSB standard 300–2700 Hz and ESSB 50–4000 Hz, CW 500 Hz and 250 Hz, AM broadcast and AM amateur — and a dashed white box shows your current filter. The standard width is drawn as a solid cyan line, the alternative one (ESSB, CW 250 Hz, AM amateur) as a dashed light-blue line.
- **RF view in AM and FM.** Demodulated audio has no carrier, so in these modes the analyser shows the station as it is on the waterfall: the carrier in the centre, the sidebands either side. Its scale is in dB above the noise.
- **Occupied width.** The line under the spectrum gives the width the tuned station occupies (the −26 dB method, measured on the waterfall) with a verdict for SSB, AM and CW: green within the norm, amber wide (an ESSB station shows amber), red for likely splatter, which is also shaded on the spectrum. It needs about 2 s of measurements; static crashes are ignored.
- **No zoom needed.** While the analyser is open, the page keeps a second, hidden waterfall connection centred on the station, at the fine resolution the measurements need — so the RF view and every RF measurement work whatever the zoom of the waterfall. It closes with the analyser. It costs about 12–14 KB/s (some 45 MB an hour) of extra data while the analyser is open; on a metered connection, close the analyser when you do not need it.
- **Tuning from the analyser.** The dial frequency in the analyser's header tunes like the main dial: hover a digit and scroll, or left-click it to step up and right-click to step down; a click beside the digits opens the number pad. A click on the mode badge opens a menu of the modes.
- **Mute.** The Mute button in the analyser's header silences the receiver while the analysis goes on — for checking your own transmission without feeding it back into your microphone. Sound muted there comes back when the analyser closes.

**SSB audio report.** In USB and LSB a report panel opens under the analyser. Over a sliding 20 s window, and only while the station is talking, it judges the tonal balance — bass (100–300 Hz) and presence (1.5–2.7 kHz) against the mid band, compared with the reference you choose: **Standard SSB**, **DX / punch** or **ESSB / hi-fi** — then compression, mains hum (lines at 50/100/150 or 60/120/180 Hz), residual carrier and the opposite sideband (both measured on the waterfall) and the occupied width. Each row gets a green, amber or red dot; a row that cannot be measured says why, usually the receive filter (bass needs the filter's low edge at about 120 Hz or lower). Nothing above 2.7 kHz is judged, though the analyser still shows it. The average shape of the voice is drawn on the analyser as a blue curve. **Store A** keeps it as the dashed curve A, to compare after the other station changes a setting; **Clear A** removes it and **↺ Restart** starts the 20 s over. **Generate a listening report** downloads an HTML file to send to the other station, with the verdicts, a picture of the spectrum and the last 20 seconds of audio. The measurements are indicative: fading and the receiver's filter and AGC affect them, so prefer Slow AGC. The analyser and the report are adapted from PhantomSDR-ORSAT by F1NSK.

**AM and FM report.** In AM, C-QUAM and FM a report panel for these modes opens under the analyser instead. Here the receiver's audio says little about the transmitter — the AM carrier is removed from the audio and the AGC sets the level — so the report judges the station mostly on the RF spectrum, over a sliding 20 s window. In **AM**: the modulation depth (average and peak, from the power of the sidebands against the carrier), the balance of the two sidebands, the carrier's offset from the dial, the audio bandwidth, mains hum and the occupied width. In **FM**: the deviation (approximate, from the 99 % bandwidth by Carson's rule), the 99 % bandwidth with the channel it fits (12.5 or 25 kHz), the frequency offset, the audio bandwidth, the CTCSS tone if there is one, and mains hum. The waterfall averages each line over about 0.1 s, so the peak depth reads lower than on an oscilloscope; a carrier that reaches the top of the waterfall's scale is too strong to measure, and the report says so. The carrier offset includes the receiver's own frequency error. **↺ Restart** and **Generate a listening report** work as in the SSB report.

### Transceiver control (CAT)

Your own transceiver and the receiver page can be kept on the same frequency: turn the rig's dial and the waterfall follows, or click a signal on the waterfall and the rig tunes to it. It only moves *your* listening session — nobody else on the receiver is affected.

**With Desktop PhantomSDR+ (4.0 or later).** The desktop application has a **Rig** menu. *Rig → Rig control...* opens a window where you choose your rig and how to reach it, and the menu itself switches the sync on and off. It syncs frequency, mode and filter width, in either direction or both, and can mute the receiver while you transmit. Besides PhantomSDR-Plus it drives **KiwiSDR, PA3FWM WebSDR and UberSDR** receivers the same way. It reaches the rig in one of four ways: Version 6.0 adds the rig's own waterfall and S-meter across the top of the receiver window (*Rig → Show rig waterfall and S-meter*) and an **Icom LAN / WiFi** connection, for example an IC-705 over WiFi.

- **Built-in** — no other software: Icom (CI-V), Yaesu (new CAT and the FT-817/857/897), Kenwood, Elecraft, FlexRadio SmartSDR CAT, QRP Labs and other Kenwood-compatible rigs.
- **Hamlib** — every rig Hamlib knows, more than 300 of them, picked from a searchable list. The Windows installers include Hamlib; on Linux install `libhamlib-utils`.
- **rigctld on the network** — a `rigctld` that is already running.
- **flrig** — for a rig that flrig already shares with fldigi, WSJT-X or a logger.

The application, its installers and its full manual are at [Desktop PhantomSDR+](https://phantomsdr.psychomed.gr/desktop.html).

**On the receiver page itself.** The **TCI-CAT** button (**CAT** in the compact layout) opens the CAT window. **TCI** connects to ExpertSDR, AetherSDR or Thetis on your computer, or to any Hamlib rig through the included bridge; **Direct USB** talks to the rig straight over its USB cable, with no other software, in Chrome, Edge, Opera or Firefox 151+ on an https:// page, and can also switch the rig on and off. **CAT Sync**, **Split** and **Mute on TX** sit on one line: Split leaves the rig where it is while you tune the page, and Mute on TX silences the page while you transmit. With an Icom that sends its scope (IC-7300 and others), a **Rig scope** switch shows that scope as a waterfall strip under the receiver's, on the same frequencies.

**With a web browser.** The [CATsync Tool for WebSDRs](https://catsyncsdr.wordpress.com/) (Windows) couples a rig to the receiver page open in your browser. It syncs frequency and mode.

**Filter width and mute on transmit** work on KiwiSDR, WebSDR and UberSDR receivers, and on a PhantomSDR-Plus receiver running 4.1.0 or later. On an older PhantomSDR-Plus frequency and mode still sync; the filter does not.

The full manual — every setting, the supported rigs, how the two sides are kept from fighting, and troubleshooting — is **[Rig Control](RIG_CONTROL.md)**.

---

## Demodulation Modes

### AM (Amplitude Modulation)

**Used for:**
- Aviation communications
- AM broadcast radio
- Some amateur radio
- Maritime communications

### QUAM (C-QUAM AM Stereo)

**Used for:**
- Medium-wave broadcasters transmitting AM stereo

**Characteristics:**
- 10 kHz wide, decoded as a stereo pair rather than mono AM
- The button label turns **green** when the receiver plays stereo: the station's 25 Hz stereo pilot is present and clean. On an ordinary AM station, in a deep fade, or when another station on the same channel spills into the stereo signal, it plays mono and the label does not turn green. Stereo starts about two seconds after you tune in
- Two decoders run side by side — a full C-QUAM decoder for the best separation while the carrier is steady, and a more robust one while it fades — and the receiver moves between them by itself. The 25 Hz pilot is filtered out of the sound
- From AM, pressing the button again switches to synchronous AM on the carrier; the label turns **yellow** and reads `SAM`. A third press returns to plain AM
- While SAM runs, a line such as `SAM +3.2 Hz · 97%` appears under the status indicators (on the digital S-meter, under VFO | mode | bandwidth): how far the station's carrier is from the dial (+ = above it) and how well the detector is locked — yellow from 85 %, grey again below 60 %. Yellow only means a steady carrier is there; it does not tell the mode: an ordinary AM carrier on a frequency marked as DRM turns it yellow too Since the receiver tunes every mode exactly to the dial, a station on its nominal frequency reads within a few tenths of a hertz; a larger figure is the station's own offset.
- C-QUAM audio is carried with Opus; every other mode uses FLAC

**Best Practices:**
- Look for the green label on strong medium-wave signals at night
- If stereo sounds unstable, `SAM` is the steadier choice on a weak carrier

### FM (Frequency Modulation)

**Used for:**
- VHF/UHF amateur radio repeaters
- Public service (police, fire, EMS)
- Commercial two-way radio
- Some satellite communications

**Filter width.** FM opens 10 kHz wide below 30 MHz. Above 30 MHz (6 m, 4 m, 2 m, 70 cm and up) it opens on the 12.5 kHz channel, shown as **12.50 kHz** under the frequency. A receiver that sends its audio at 12 kHz demodulates 11.96 kHz of that channel, the widest it can take, which holds a whole 12.5 kHz FM signal. A width you set by dragging the filter edges is kept and shown as it is.

### USB (Upper Sideband)

**Used for:**
- HF amateur radio (above 10 MHz)
- Most HF digital modes
- Maritime communications (above 8 MHz)

### LSB (Lower Sideband)

**Used for:**
- HF amateur radio (below 10 MHz)
- Some HF digital modes
- Maritime communications (below 8 MHz)

### CW (Continuous Wave / Morse Code)

**Used for:**
- Amateur radio telegraphy
- Navigational beacons
- Time signal stations

**Filter:** CW opens 250 Hz wide (±125 Hz around the tone). For narrower listening the **IF Filters** window has **100 Hz** and **250 Hz** buttons, and the passband edges can be dragged narrower still; at 100 Hz the signal has to be tuned within about ±50 Hz. The CW decoder and the MORSE markers set their own ±250 Hz filter while they run.

### CW-L (CW, Lower Sideband)

The same 250 Hz Morse filter as **CW**, but the tone is taken from below the carrier instead of above it. Use it when a signal is easier to copy on the low side, or when an interfering carrier sits just above the one you want.

**There is no CW-L button on the desktop page.** Its mode row is `USB · LSB · CW · AM · QUAM · FM · IQ`. CW-L is offered on the simplified `/mobile` page, and on the desktop it can still be set by a link or a bookmark that names it.

Links written for KiwiSDR or UberSDR work too: `modulation=CWU` (or `CW-U`) opens in CW and `modulation=CWL` in CW-L.

### WBFM (Wideband FM)

**Used for:**
- FM broadcast radio (88-108 MHz)
- Some satellite downlinks

### IQ (raw I/Q)

**Used for:**
- Recording a piece of the band to play back later in HDSDR, SDR#, SDR++ or SDRuno
- Listening with another program — a KiwiSDR client can ask for it too

**Characteristics:**
- 12 kHz of the band centred on the dial, as I and Q — heard as stereo, I on the left and Q on the right, the way a KiwiSDR plays it. It sounds like hiss: it is the signal before any demodulation
- Sent lossless (FLAC), never with Opus, which would destroy the I/Q
- The level follows the band: noise stays quiet (about −45 dBFS) and a strong station is brought to about −20 dBFS. NR, NB, NS, AN, AI and the squelch are not applied, and choosing IQ switches off any decoder that is running
- **Audio** under *Recording Options* records the I/Q; when you stop, **Download IQ** saves it as a WAV file (16-bit stereo, 12 kHz) named for example `PhantomSDR_20261026_031500Z_6030000Hz_IQ.wav`. HDSDR, SDR# and SDRuno read the frequency and the time from the file, SDR++ from the name, so the recording opens already tuned
- The station decides: the button appears only where `[server] iq` is on (the default)

**Best Practices:**
- Put the station you want in the middle — the recording covers ±6 kHz around the dial (±12 or ±24 kHz in a wider IQ, below)
- To hear one station, a normal mode is simpler; IQ is for recording, for other software and for hearing several stations at once (below)

#### Wider IQ: 24 and 48 kHz

Where the station offers it, the IQ Demodulators panel has **Width: 12 kHz · 24 kHz · 48 kHz**. 24 kHz takes in DRM's wide modes or a station with both its neighbours, 48 kHz a whole group of broadcast stations or a CW/digital sub-band. The waterfall passband and the panel's picture follow the width, a recording is made at it (a WAV at 24 or 48 kHz), and your browser remembers the choice. A wider IQ costs the station more upload — about 0.7 Mbit/s per listener at 24 kHz and 1.4 Mbit/s at 48 kHz, against 0.35 at 12 kHz — so the station decides how many listeners may have it at once; when every place is taken you stay at 12 kHz (the panel says so) and the page asks again every 30 seconds. For Dream or another program on a virtual cable at 48 kHz, set the cable to 48 kHz as well. KiwiSDR clients always get 12 kHz.

#### IQ demodulators

While the receiver is in IQ, an **IQ Demodulators** panel opens under the decoders. It runs up to six receivers on the I/Q in your browser — the receiver is not retuned and the station's computer does no extra work:

- The picture shows the whole IQ width (12, 24 or 48 kHz) around the dial with the real frequencies; each demodulator is a coloured band, its own dial a line inside it. Click the picture to move the selected demodulator there; the mouse wheel over it moves it by 10 Hz (Shift 100 Hz)
- Each row has the mode (USB, LSB, CW, AM, DSB, FM), the frequency with « ‹ › » buttons (100 and 10 Hz), a level bar, **M** to mute and **✕** to remove. The selected row also has **Width**, **Volume** and **Pan**
- **DSB** follows the carrier by itself (a carrier-tracking loop): put it within a few tens of Hz of the carrier and the audio stays clean and steady, for suppressed-carrier DSB as well as for AM, where it works as synchronous AM
- **+ Add** adds a demodulator at the dial, up to six. **Demodulators** / **Raw I/Q** chooses whether you hear them or the plain I/Q
- They are set relative to the dial, so tuning the receiver moves them all together; a station more than 6 kHz from the dial is not in the stream
- Example: a DX station working split — one LSB demodulator on the DX, panned left, and one on the callers a few kHz up, panned right
- Your demodulators are remembered in your browser. The noise controls (NR, NB, NS, AN, AI) do not act in IQ: narrow **Width** instead

---

## Digital Decoders

PhantomSDR-Plus includes built-in decoders for digital modes. For a complete guide, see [Decoders](DECODERS.md).

The quickest way in is the **Decoders** button row on the main panel, just below **Wheel Tuning Steps**: ten buttons — **FT8, FT4, FT2, JS8, CW, WSPR, FAX, SSTV, NAVTX, FLDIGI** — that each start their decoder, switch the master Decoder toggle ON and scroll the decoder's window into view in a single press. The button stays blue while the decoder runs; press it again to stop the decoder and close its window. The **Decoder Options** dropdown still works exactly as before and stays in sync with the buttons.

**RADE-v2U**, **RADE-v1L** and **RADE-v1U** (RADE digital voice) have their own buttons next to the **Modes** heading and inside the **Modes** and **Bands** popup windows, and work the same press-on / press-off way. **RADE-v2U** starts RADE V2, always on USB; **RADE-v1L** and **RADE-v1U** start RADE v1.

---

## Keyboard Shortcuts

Keyboard shortcuts for faster operation.

---

### Frequency Control

**Arrow keys** tune from anywhere on the page:

- **Arrow Up / Down**: ±10 Hz; hold **Shift** for ±1 kHz, **Ctrl** (or **Cmd**) for ±100 kHz, **Shift + Ctrl** for ±1 MHz
- **Arrow Left / Right**: ±100 Hz; hold **Shift** for ±10 kHz, **Ctrl** (or **Cmd**) for ±500 kHz, **Shift + Ctrl** for ±10 MHz
- **Right Ctrl**: drops the fraction, tuning to the whole kHz at or below the current frequency

In the chat box, and whenever a slider, a list or a text field has the keyboard focus, the arrow keys work on that control instead of tuning.

**Mouse on the frequency display**: hover a digit, then scroll up or left-click to raise it and scroll down or right-click to lower it, each time by the digit's own place value (nine digits, 100 MHz down to 1 Hz). Between the digits the wheel steps by the band's tuning step (1 kHz unless the band plan sets another); hold **Shift** for 1 kHz, **Alt** for 10 kHz. A click anywhere else in the black frequency / S-meter box opens the number pad (Method 2 under *Tuning to a Frequency*).

**Mouse wheel over the waterfall**: zooms. Hold **Ctrl** (or **Cmd**) or **Shift** to tune instead of zooming, and **Shift + Ctrl** together to snap to the nearest whole kHz.

**Escape** closes the open pop-up window — Modes, Bands, IF Filters, TCI-CAT, Equalizer, Compressor, Bookmarks, Users, Statistics and the others — just as its ✕ does, also while the cursor is in one of its fields. With two open, the top one closes first.

> There are no Page Up / Page Down shortcuts.

### Screen Readers

PhantomSDR-Plus can be used by blind and low-vision listeners with a screen reader: NVDA, JAWS or Narrator on Windows, VoiceOver on the Mac and on iPhone/iPad, TalkBack on Android, Orca on Linux, ChromeVox on ChromeOS. Every button, slider and list has a spoken name, and pop-up windows opened from the keyboard take the focus and give it back when they close. Nothing changes on the screen for sighted listeners.

Every pop-up window — Keyboard Shortcuts, Connected Users, User Statistics, System Resources, the CTCSS tone picker, EiBi, the HFDL map, the emoji picker and the frequency number pad — is read as a window with its name. Opened from the keyboard, it takes the focus; **Escape** closes it and the focus goes back to the button that opened it. Buttons that open a panel (the audio analyser, QRSS, FreeDV Reporter, the emoji picker, Open Additional Info) say whether it is open.

These shortcuts work anywhere on the page, also while typing in a field:

- **Alt + Shift + F**: say the frequency, mode and bandwidth
- **Alt + Ctrl**: open the frequency number pad (press both keys together and let go)
- **Alt + Shift + S**: say the signal strength (S-units and dBm) and the SNR
- **Alt + Shift + R**: read the decoders' text aloud, on / off (FT8, FT4, FT2, JS8, WSPR, CW, NAVTEX, the FLDIGI window, HFDL, DSC, HF Selcall and ALE)
- **Alt + Shift + C**: read new chat messages aloud, on / off
- **Alt + Shift + H**: say these shortcuts

On a Mac, Alt is the **Option** key. The two reading switches stay off until you turn them on, and the browser remembers them. After tuning with the arrow keys, or changing mode with **l**, **u**, **a**, **q** or **f**, the new frequency and mode are said once the keys stop. With NVDA or JAWS the single-letter mode keys need focus mode (NVDA + Space), because in browse mode the screen reader uses those letters itself; the Alt + Shift shortcuts work in both.

On a phone, use the /mobile page: the frequency, the steps, the modes and the tabs have names and say which one is selected, the S-meter can be read, the **+** and **−** buttons say the new frequency, and new chat messages are read aloud while the Chat tab is open.

---

## Bookmarks

Save your favorite frequencies for quick access. You can also export the list of bookmarks and save it locally, then import the list into any other PhantomSDR.

When bookmarks and markers overlap:

🔵 Bookmarks (thin cyan frame, yellow text) appear on top <br /> 🟡 Yellow markers appear underneath <br />
✅ Bookmark clicks take priority <br />


### Adding a Bookmark

1. Tune to desired frequency
2. Click "Bookmarks" button
3. Click "Add Bookmark"
4. Enter description
5. Click "Save"

┌──────────────┬────────────────┬────────┐ │ Bookmark name│Label (optional)│ [Add]  │ └──────────────┴────────────────┴────────┘

### How to Use:

**Add bookmark:**
- Name: "Local News Station"
- Label: "NEWS"
- Click Add

**View on waterfall:**
- Zoom in until markers appear
- See marine blue box with "NEWS" in bold yellow

**Click bookmark:**
- Tunes to frequency
- Sets demodulation mode
- Works exactly like clicking a marker

### Managing Bookmarks
- **Edit**: Click pencil icon next to bookmark
- **Delete**: Click trash icon next to bookmark
- **Export**: Download bookmarks as JSON file
- **Import**: Upload bookmarks from JSON file

### Sharing Bookmarks

1. Click "Export Bookmarks"
2. Share the JSON file with others
3. Recipients click "Import Bookmarks"
4. Select your file
---

## Mobile Usage

PhantomSDR-Plus works great on mobile devices!

### Two mobile views

There are two ways to use the receiver on a phone:

- **`http://your_server:PORT/mobile`** — the simplified page. No waterfall, so it uses roughly half the data. Frequency entry, tuning steps, modes, S-meter, bands, bookmarks, users and chat.
- **The extended view** — the main interface's own phone layout, with the waterfall and the full set of controls.

Switch between them with the buttons at the bottom of `/mobile` (**Mobile extended view**, **Full desktop view**) and the **Simplified mobile** button in the extended layout.

**On a phone the frequency stays in the middle.** In the extended view the tuned frequency is always in the centre of the waterfall: a tap, typed digits, a band button or a link slides the view, at the zoom you chose, so the new frequency is centred. A finger drag on the waterfall turns the frequency like a knob — the band slides under the fixed indicator. The desktop layout is unchanged.

**Your frequency follows you.** Switching view keeps you on the same signal — the frequency and mode travel in the link, so you no longer land back on the receiver's default frequency. The address bar tracks your tuning as well, which means reloading the page, bookmarking it, or sending the link to someone else all return to that exact frequency.

**The mode follows the band plan on both pages.** Tune into a segment marked AM, LSB, USB or CW — by typing a frequency, stepping to it or pressing a band button — and the receiver switches to that mode, on the simplified page as well as the full interface. A mode you pick by hand stays put while you move around inside the same segment, and outside the defined bands your mode is left alone. While RADE (RADEL/RADEU) is running it keeps the receiver, so tuning does not interrupt it.

When you switch between the two views your current mode travels with you, but if the view you are switching to has no equivalent for it, the mode for that frequency is taken from the band plan — a broadcast frequency arrives in AM, 40 m in LSB, a CW segment in CW. `SAM` on the simplified page becomes AM with the synchronous detector in the extended view, and back again. `RADEL` and `RADEU` exist only on the simplified page, so switching away from one of those keeps your frequency and lets the band plan pick the mode.

A frequency outside the receiver's coverage is pulled back to the nearest edge, so an old link can never strand you off-band.

## Troubleshooting

### No Audio

**Possible causes:**
1. Browser muted → Check browser volume controls
2. System muted → Check computer volume
3. Weak signal → Tune to stronger signal (S7+)
4. Wrong mode → Try different demodulation modes

**Solutions:**
1. Click a strong signal (orange/red on waterfall)
2. Check browser isn't muted (look for mute icon in tab)
3. Try a different frequency
4. Reload the page (F5)

### Distorted Audio

**Possible causes:**
1. Overdriven signal → Signal too strong
2. Wrong mode → AM signal on SSB mode, etc.
3. Interference → Adjacent signals bleeding over

**Solutions:**
1. Reduce volume
2. Try different demodulation mode
3. Use narrower filter bandwidth
4. Tune away from interfering signals

### Audio Breaks Up or Lags Behind

**Possible causes:**
1. Irregular connection → packets arrive late and the buffer runs dry
2. Busy phone or computer → the browser cannot keep up

**Solutions:**
1. Move the buffer one step higher (see *Audio Buffer and Delay*)
2. Prefer Wi-Fi or a cable to mobile data
3. Close other tabs and apps

For a closer look, open the page with `?diag=1` added to its address (for example `http://your_server:PORT/mobile?diag=1`). The /mobile page then shows the delay, how irregular the connection is and how the buffer is doing under its controls; the desktop page writes the same line to the browser console (F12) every ten seconds. Useful when reporting a problem to the station operator.

### Waterfall Not Updating

**Possible causes:**
1. Network issue → Slow or interrupted connection
2. Browser performance → Too many tabs open
3. Server overload → Too many users

**Solutions:**
1. Check internet connection
2. Close unnecessary browser tabs
3. Reload page (F5)
4. Try again later when fewer users online

### Can't Tune to Frequency

**Possible causes:**
1. Frequency out of range → SDR doesn't cover that frequency
2. Typing wrong format → Use correct format (e.g., "14200" not "14.200.000")

**Solutions:**
1. Check SDR's frequency coverage (shown on page)
2. Use frequency format examples provided
3. Click on waterfall instead

---

**Enjoy exploring the radio spectrum with PhantomSDR-Plus!**

**73 (Best regards) de SV1BTL, 9A7AOF, F1NSK & SV2AMK**

For installation instructions, see [INSTALLATION.md](INSTALLATION.md). For technical details, see [PROJECT_STRUCTURE.md](PROJECT_STRUCTURE.md).
