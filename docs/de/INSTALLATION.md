# PhantomSDR-Plus Installationsanleitung für Systembetreiber

Diese ausführliche Anleitung führt Sie durch Installation und Konfiguration von PhantomSDR-Plus auf Ihrem Server.

---

## Inhaltsverzeichnis

1. [Systemanforderungen](#systemanforderungen)
2. [PhantomSDR-Plus installieren](#phantomsdr-plus-installieren) — das Skript und [was es erledigt](#was-das-installationsskript-erledigt)
3. [Autorun-Spot-Reporter (FT8/FT4/WSPR)](#autorun-spot-reporter-ft8ft4wspr)
4. [Emulation von KiwiSDR-Clients (optional)](#emulation-von-kiwisdr-clients-optional)
5. [Konfiguration](#konfiguration)
6. [Gerätespezifische SDR-Einrichtung](#gerätespezifische-sdr-einrichtung)
7. [Test und Überprüfung](#test-und-überprüfung)
8. [Automatischen Start einrichten](#automatischen-start-einrichten)
9. [CPU-Überhitzungsschutz](#cpu-überhitzungsschutz)
10. [Fehlerbehebung](#fehlerbehebung)

---

## Systemanforderungen

### Unterstützte Betriebssysteme

**Primär (empfohlen):**
- Ubuntu 22.04 LTS (Jammy), 24.04 LTS (Noble) und 26.04 LTS (Resolute) — 24.04 empfohlen
- Debian 12 (Bookworm) und Debian 13 (Trixie)

**Alternative:**
- Fedora (aktuelle stabile Version)
- Arch Linux (Rolling Release)
- openSUSE Tumbleweed (nicht Leap — siehe Hinweis weiter unten)

### Hardwareanforderungen

**Mindestkonfiguration:**
- CPU: Zweikernprozessor (2 GHz oder mehr)
- RAM: 4 GB
- Speicher: 10 GB freier Platz
- Netzwerk: 100-Mbit/s-Verbindung

**Empfohlene Konfiguration:**
- CPU: Vierkerner oder besser (Ryzen 5 2600, Intel i5-6500T oder besser)
- RAM: 8 GB oder mehr
- Speicher: SSD ab 20 GB
- GPU: AMD/NVIDIA mit OpenCL-Unterstützung (sehr empfehlenswert)
- Netzwerk: 1-Gbit/s-Verbindung

**Hochleistungskonfiguration:**
- CPU: 6 Kerne oder mehr (Ryzen 7, Intel i7 oder besser)
- RAM: 16 GB oder mehr
- Speicher: NVMe-SSD
- GPU: dedizierte GPU mit OpenCL-/CUDA-Unterstützung
- Netzwerk: 1 Gbit/s oder besser

---

## PhantomSDR-Plus installieren

### Repository klonen und Installer starten

```bash
cd ~
git clone https://github.com/sv1btl/PhantomSDR-Plus
cd PhantomSDR-Plus
bash install.sh
```

Der Installer stellt zuerst einige Fragen zu Ihrer Station — der Empfänger, was empfangen werden soll, Rufzeichen und Locator, Ihre Adresse im Internet und welche Zusatzmodule Sie möchten — und installiert danach alles selbstständig, ohne weitere Fragen. Am Ende startet er den Empfänger und zeigt die Adresse, die Hörer verwenden, und den einen Port, der am Router geöffnet werden muss (9000, sofern Sie keinen anderen gewählt haben). Die Fragen sind zwei Abschnitte weiter unten beschrieben, unter *Die Stationsfragen*.

Geben Sie `bash install.sh` genau so ein: Es gibt keinen `chmod`-Schritt. Eine als ZIP oder über die GitHub-Webseite heruntergeladene Kopie hat keine Ausführungsrechte, und der Installer setzt sie selbst.

> **PhantomSDR-Plus läuft bereits?** Nicht neu installieren — aktualisieren. Holen Sie den Updater einmal und starten Sie ihn; er zeigt, was sich ändern würde, und fragt, bevor er etwas schreibt. Konfiguration, Marker, Admin-Passwort, Frequenzliste und Chatverlauf werden nie angetastet:
>
> ```bash
> cd ~/PhantomSDR-Plus
> curl -fLO https://raw.githubusercontent.com/sv1btl/PhantomSDR-Plus/main/update.sh
> bash update.sh
> ```
>
> Einzelheiten stehen im Kapitel *PhantomSDR-Plus aktualisieren*. Den Installer erneut über eine laufende Station laufen zu lassen, ist nur nötig, wenn ein Neubau scheitert, weil Systempakete fehlen.

Nehmen Sie das Skript, das zu Ihrem System passt. Alle leisten dieselbe Arbeit und stellen dieselben Fragen; nur der Paketmanager unterscheidet sich:

| System | Skript |
|---|---|
| Ubuntu 22.04 / 24.04 / 26.04, Debian 12 / 13 | `./install.sh` |
| Fedora | `./install_fedora.sh` |
| Arch | `./install_arch.sh` |
| openSUSE Tumbleweed | `./install_opensuse.sh` |

> **Ein Installationsskript für jede Debian- und Ubuntu-Version.** `install.sh` liest `/etc/os-release` und die installierte Boost-Version und passt sich selbst an; die früheren `install_ubuntu22.sh`, `install-Deb12.sh` und `install_ubuntu26.sh` sind entfallen. Es setzt `DEBIAN_FRONTEND=noninteractive`, damit das mit `python3-matplotlib` hereinkommende `tzdata` den Lauf nicht anhalten kann, um nach Ihrer Zeitzone zu fragen — und dann die Antwort verschluckt, die für die nächste Frage gedacht war. Unter Jammy ruft es direkt `install_rade_ubuntu22.sh` auf, denn Jammys `python3-websockets` ist 10.1, RADE braucht aber 11.0 oder neuer. Es weiß, wo `intel-opencl-icd` in jeder Version liegt: in den Repositories bei 22.04 und 26.04, in `non-free` bei Debian 12 und in Intels eigenem Grafik-Repository bei 24.04 und Debian 13. Und wo Boost 1.87 oder neuer ist, ist der websocketpp-Header-Patch nicht mehr optional — das Skript prüft, dass er angekommen ist, und baut sonst gar nicht erst. Ein neuerer Compiler wird nie gebraucht: Der Standard-GCC akzeptiert `-std=c++23` auf allen fünf Versionen, installieren Sie dafür also kein `gcc-12`.

Die Installation läuft in 22 nummerierten Schritten. Da die Stationsfragen am Anfang beantwortet werden, hält keiner der Schritte für eine Frage an; nur das sudo-Passwort wird abgefragt, einmal, direkt nach den Fragen, und bleibt für den ganzen Lauf gültig. `PHANTOM_CLASSIC=1` stellt die alte Arbeitsweise wieder her — jede Frage in ihrem eigenen Schritt, eingerahmt von einem **⌨️  YOUR INPUT IS NEEDED**-Banner. Jede Antwort lässt sich auch über die Umgebung vorgeben, für einen vollständig unbeaufsichtigten Lauf (`PHANTOM_NONINTERACTIVE=1`); siehe *Unbeaufsichtigt installieren* weiter unten.

**Jeder Lauf schreibt `install.txt`.** Wenn das Installationsskript fertig ist — oder auf halbem Weg abbricht — schreibt es einen Bericht nach `install.txt` im PhantomSDR-Plus-Verzeichnis: das Ergebnis, jeden der 22 Schritte als OK / SKIPPED / PARTIAL / FAILED, was erkannt wurde (Distribution, Boost, Compiler, Node.js), welche Komponenten installiert wurden, und jede aufgetretene Warnung. Ein fehlgeschlagener Lauf hinterlässt einen Bericht, der beim gescheiterten Schritt endet, mit dem Grund und dem Hinweis, dass das Skript gefahrlos erneut laufen darf. Es ist die erste Datei, die man liest, wenn etwas nicht funktioniert hat, und die erste, die man an einen Fehlerbericht hängt. Jeder Lauf überschreibt sie — heben Sie eine Kopie auf, wenn Sie zwei Installationen vergleichen wollen.

> **Ubuntu 26.04, Arch und openSUSE Tumbleweed lassen sich übersetzen, sind aber noch nicht im Funkbetrieb erprobt.** Alle drei bringen ein Boost neuer als 1.87, das die `io_service`-API entfernt hat, für die das mitgelieferte websocketpp 0.8.2 geschrieben wurde. Die gepatchten Header, die das Installationsskript hineinkopiert, überbrücken das (`io_context`, `executor_work_guard`, `boost::asio::post`, der moderne Resolver), und wo Boost 1.87 oder neuer ist, behandelt das Skript den Patch als zwingend statt optional — es prüft, dass die Kopien angekommen sind, und baut sonst nicht. Eine vollständige Installation samt Empfängertreiber und allen optionalen Komponenten wurde in Containern auf Boost 1.90 (Ubuntu 26.04), 1.91 (openSUSE Tumbleweed) und 1.92 (Arch) durchgängig verifiziert. Das belegt, dass der Server kompiliert und startet — nicht, dass er stundenlang einen Empfänger bedient. Behandeln Sie alle drei als im Produktivbetrieb ungetestet, bis jemand berichtet.

> **openSUSE heißt hier Tumbleweed.** Dort ist `install_opensuse.sh` geprüft. Leap 15.6 funktioniert nicht: In seinen Repositories gibt es überhaupt kein `liquid-dsp-devel`, das das Backend braucht, und Boost liegt nur unter versionierten Paketnamen vor. Leap zu unterstützen hieße, fremde OBS-Repositories einzubinden — das bleibt vorerst außen vor.

### Die Stationsfragen

`configure-station.sh` — vom Installer zu Beginn aufgerufen und jederzeit auch allein ausführbar — stellt fünf Gruppen von Fragen. ENTER übernimmt den Wert in eckigen Klammern; bei einem erneuten Aufruf sind die vorherigen Antworten die Vorgaben.

| # | Frage | Hinweise |
|---|---|---|
| 1 | Welcher Empfänger | Der angeschlossene wird erkannt und vorgeschlagen (RX888, RTL-SDR, RSP1A, Airspy HF+, HackRF, Fobos). Bei einem RTL-SDR wird zusätzlich gefragt, ob es ein Blog V4 ist. |
| 2 | Was empfangen werden soll | Fertige Auswahl je Empfänger (z. B. *HF 0–30 MHz* für den RX888, *2 m* für einen RTL-SDR) oder eigene Mittenfrequenz und Abtastrate. |
| 3 | Ihre Station | Rufzeichen, Name, E-Mail, QTH-Locator, Ort und Land, Antenne, Computer, ITU-Region (aus dem Locator vorgeschlagen). |
| 4 | Internet | Ihre öffentliche Adresse (IP oder DNS-Name) und ob der Empfänger bei sdr-list.xyz und auf der websdr.org-Karte erscheinen soll. Außerdem, ob der Empfänger zusätzlich über https:// angeboten wird (braucht einen DNS-Namen). Einen Namen oder eine IP eingeben, keinen Port — der Port kommt in Schritt 5. |
| 5 | Ports und Zusatzmodule | Admin-Panel, FreeDV RADE, DRM, Statistik, WebSDR-Relay, Start beim Booten — und der öffentliche Port. |

Die Antworten werden in **`station.conf`** gespeichert, und daraus schreibt der Assistent alles, was zueinander passen muss: die `config-<empfänger>.toml` des Empfängers (Abtastrate, Frequenz, Port, Verzeichniseinträge, websdr.org), `frontend/site_information.json` und die Einstellungen des Relays. Die Startskripte lesen Frequenz und Abtastrate selbst aus `station.conf`, sie werden also nie bearbeitet. Geändert werden nur die Einstellungen, die dem Assistenten gehören, und jede Datei wird vorher nach `<name>.bak-<datum>` kopiert.

**Am Router muss nur ein einziger Port offen sein.** Alles, was Hörer nutzen, läuft darüber:

| Port | Was | Am Router öffnen |
|---|---|---|
| 9000 | die Empfängerseite — `proxy.py`, das auch `/admin`, `/rade`, `/drm`, `/stats` und `/relay` durchreicht | **ja, nur diesen** |
| 9001 | spectrumserver | nein |
| 9010 | Admin-Panel | nein |
| 9011 | Statistikserver | nein |
| 9012 | FreeDV-RADE-Decoder | nein |
| 9013 | WebSDR-Diversity-Relay | nein |
| 9015 | DRM-Decoder | nein |

Ein Port, der auf dem Computer schon belegt ist, wird zugunsten des nächsten freien übersprungen. Um später etwas zu ändern:

```bash
bash configure-station.sh          # erneut fragen (ENTER behält jede Antwort)
bash configure-station.sh --show   # die aktuellen Antworten anzeigen
```

Auf einer installierten Station trägt der Assistent die Änderung danach überall ein, wo sie gebraucht wird — neue Ports in `admin_config.json` und in den Statistikdienst, einen neuen Empfänger in den Start beim Booten — und fragt einmal, ob die Seite neu gebaut und neu gestartet werden soll, was läuft. Einen Port zu ändern ist damit dieser eine Befehl, plus die Weiterleitung am Router, falls sich der öffentliche Port geändert hat. Der öffentliche Port muss 1024 oder höher sein, weil der Proxy nicht als root läuft: Um auf Port 80 erreichbar zu sein, behalten Sie hier 9000 und leiten am Router den äußeren Port 80 darauf weiter.

### Was das Installationsskript erledigt

Nichts muss vorher von Hand vorbereitet werden — keine Abhängigkeitsliste zum Einfügen, kein Node.js zum Herunterladen, keine OpenCL-Pakete zum Suchen. Rechnen Sie mit etwa zwanzig Minuten bis deutlich über einer Stunde, je nach Rechner und danach, ob RADE installiert wird (dessen Download ist der lange Teil).

| # | Schritt |
|---|---|
| 1 | Zeigt die gerade laufenden PhantomSDR-Plus-Dienste und bietet an, sie anzuhalten, bevor etwas angefasst wird (nur auf einem Rechner, der sie schon hat) |
| 2 | Erkennt die Distribution — danach kommen die Stationsfragen und einmal das sudo-Passwort |
| 3–6 | Installiert alle Build-Abhängigkeiten, mit Node.js 22 über nvm, falls das System-Node fehlt oder zu alt ist |
| 7 | Baut das Backend mit meson |
| 8 | Baut den Treiber Ihres Empfängers mit seiner udev-Regel, damit der Server nie `sudo` für das Gerät braucht |
| 9 | Schreibt die `.toml` des Empfängers und `site_information.json` aus Ihren Antworten |
| 10–11 | Installiert die Frontend-Abhängigkeiten und baut die Desktop- und die `/mobile`-Seite |
| 12 | Installiert OpenCL für die gefundene Hardware |
| 13 | Installiert das Admin-Panel — oder ohne es nur den Proxy auf dem öffentlichen Port |
| 14–16 | Installiert WebSDR-Relay, FreeDV RADE, DRM und den Statistikserver, falls gewählt |
| 17 | Wendet die gepatchten websocketpp-Header erneut an und prüft sie |
| 18 | Installiert die KiwiSDR-Client-Emulation, damit Kiwi-Clients wie AetherSDR sich verbinden können |
| 19 | Baut das Backend aus den gepatchten Quellen neu |
| 20 | Wählt den FFT-Beschleuniger — OpenCL nur, wenn ein Gerät tatsächlich antwortet, sonst die CPU — und richtet den Start beim Booten ein, falls gewählt, und richtet https:// ein, falls gewählt |
| 21 | Startet den Empfänger |
| 22 | Gibt die Zusammenfassung aus: die Adresse für Hörer, den weiterzuleitenden Port und jeden Schritt mit seinem Ergebnis |

#### Unbeaufsichtigt installieren

Jede Frage hat eine Umgebungsvariable, die sie überschreibt, und das Installationsskript wechselt von selbst auf die Vorgaben, wenn stdin kein Terminal ist (eine Pipe, ein Container, ein CI-Job). Das gilt in allen vier gleichermaßen: `install.sh`, `install_arch.sh`, `install_fedora.sh` und `install_opensuse.sh`. Mit `PHANTOM_NONINTERACTIVE=1` läuft alles durch, ohne zu fragen:

| Variable | Wirkung |
|---|---|
| `PHANTOM_NONINTERACTIVE=1` | answer every question with its default |
| `PHANTOM_SDR=1…7` | RX888 · RTL-SDR · SDRplay RSP1A · skip · Fobos · Airspy HF+ · HackRF (default 4) |
| `PHANTOM_RTLSDR_V4=y\|n` | RTL-SDR Blog V4 driver (default n) |
| `PHANTOM_SITE_EDIT=y\|n` | open `site_information.json` in an editor |
| `PHANTOM_OPENCL=y\|n` | install OpenCL (default y) |
| `PHANTOM_OPENCL_PROVIDER=1\|2\|3` | Intel · Mesa/Rusticl · POCL (default: from the detected hardware) |
| `PHANTOM_ADMIN=y\|n` | admin panel (y interactive, n unattended) |
| `PHANTOM_RADE=y\|n` | RADE / FreeDV (y interactive, n unattended) |
| `PHANTOM_DRM=y\|n` | DRM decoder (default y) |
| `PHANTOM_STATS=y\|n` | statistics server (y interactive, n unattended) |
| `PHANTOM_KIWI=y\|n` | KiwiSDR client emulation (default y) |
| `PHANTOM_RECOMPILE=y\|n` | final rebuild (default y) |
| `PHANTOM_CURLPP=y\|n` | ohne curlpp fortfahren — nur Arch und openSUSE (Vorgabe y) |
| `PHANTOM_FIX_CLOCK_SKEW=y\|n` | Zeitstempel der Quelldateien zurücksetzen, die in der Zukunft liegen, damit meson bauen kann (Vorgabe y) |
| `PHANTOM_START_RECEIVER=y\|n` | den Empfänger am Ende starten (Vorgabe y) |
| `PHANTOM_CLASSIC=1` | keine Stationsfragen: alles wird unterwegs gefragt, wie früher |
| `STATION_…=…` | jede Antwort auf die Stationsfragen, z. B. `STATION_RECEIVER=rtl STATION_CALLSIGN=SV1XYZ` — siehe den Kopf von `configure-station.sh` |

Mit den Stationsfragen holen sich die gewählten Zusatzmodule ihre Antworten aus `station.conf` und laufen ohne Terminal, sodass ein unbeaufsichtigter Lauf sie einschließt, ohne dass sie hier genannt werden müssen.

Die drei mit *n unbeaufsichtigt* markierten Unterinstallationsskripte sind selbst interaktiv, ein unbeaufsichtigter Lauf überspringt sie deshalb, statt an ihren Fragen hängenzubleiben. Nennen Sie sie ausdrücklich, um sie einzuschließen:

```bash
# a complete unattended install for an RX888 MkII
PHANTOM_NONINTERACTIVE=1 PHANTOM_SDR=1 ./install.sh

# ... and with the admin panel, RADE and the statistics server too
PHANTOM_NONINTERACTIVE=1 PHANTOM_SDR=1 \
  PHANTOM_ADMIN=y PHANTOM_RADE=y PHANTOM_STATS=y ./install.sh
```

Nach einem Neustart sind die RX888-udev-Regeln und ein eventueller OpenCL-Treiber vollständig wirksam; das Skript sagt Ihnen, wann ein Neustart oder eine neue Anmeldung nötig ist.

Beim Einrichten des Admin-Panels bietet der Installer auch die beiden systemd-Units an und **empfiehlt dringend**, sie anzunehmen: Der CPU-Überhitzungsschutz läuft im Panel, ohne sie lässt ein Neustart oder ein Absturz die Maschine ungeschützt. Das Angebot entfällt automatisch dort, wo systemd nicht läuft (Container, WSL1, OpenRC) — siehe [Admin-Panel-Handbuch](ADMIN_PANEL_SETUP.md).

Jedes Extra ist ein normales Skript, das Sie jederzeit auch einzeln starten können — `./setup_admin.sh` ([Handbuch](ADMIN_PANEL_SETUP.md)), `./install_rade.sh` ([Handbuch](RADE_README.md)), `./setup-drm.sh` ([DRM-Decoder](DECODERS.md#13-drm)), `./install-stats-server.sh` ([Handbuch](sdr-stats/README.md)), `./setup-rx888-udev.sh` und die Empfänger-Skripte `./setup-rsp1a.sh`, `./setup-fobos.sh`, `./setup-airspyhf.sh` und `./setup-hackrf.sh` — genau diese ruft das Installationsskript auf.

---

## Autorun-Spot-Reporter (FT8/FT4/WSPR)

PhantomSDR-Plus bringt einen optionalen **Autorun-Spot-Reporter** mit (im Verzeichnis `autorun/`). Er dekodiert FT8/FT4/WSPR serverseitig direkt vom Empfänger und lädt die Spots zu den Reporting-Netzwerken hoch:

- **FT8 / FT4 → PSK Reporter** (IPFIX/UDP)
- **WSPR → wsprnet.org** (HTTP)

Er wird vollständig über den Reiter **Admin-Panel → „Spot Reporting"** gesteuert, und **das Reporting ist standardmäßig AUS** — es wird nichts gesendet oder hochgeladen, bis Sie es dort aktivieren. Der Decoder läuft als eigener Node.js-Daemon und greift den Ton des Empfängers lokal ab, benötigt also keine zusätzliche HF-Hardware.

### Voraussetzungen

| Voraussetzung | Anmerkungen |
|---------------|-------------|
| **Node.js 22+** | Dieselbe Laufzeitumgebung, die der Frontend-Build ohnehin braucht — im Node.js-Schritt installiert. |
| **npm-Pakete `ws` + `cbor-x`** | Werden über `autorun/node_modules` aufgelöst, einen Symlink auf das `node_modules` des Frontends (beide Pakete sind in `frontend/package.json` deklariert). |
| **`util-linux`** (`taskset`) | Die Schaltfläche „Start" im Admin-Bereich bindet den Daemon per `taskset` an die E-Cores. Praktisch auf jeder Distribution vorhanden; die Installer fügen es ausdrücklich hinzu. |
| **Rufzeichen + Locator** | Werden aus `frontend/site_information.json` gelesen (`siteSysop` / `siteGridSquare`), sofern nicht im Admin-Reiter überschrieben. Spots werden unter diesem Rufzeichen hochgeladen. PSK Reporter und WSPRnet erhalten nur einen Locator mit 4 oder 6 Zeichen — ein längerer (KM17VX69JA) wird auf sein Feld gekürzt (KM17VX). |

> ⚠️ **Melden Sie nur, was Sie tatsächlich empfangen.** Spots werden unter Ihrem Rufzeichen in öffentliche Netze hochgeladen — aktivieren Sie nur Bänder/Betriebsarten, die Ihr Empfänger wirklich hört, und verwenden Sie Ihren korrekten Locator.

### Automatische Installation

`install.sh` (und die distributionsspezifischen Varianten `install_arch.sh`, `install_fedora.sh`, `install_opensuse.sh`) erledigen alles für Sie: Sie installieren Node.js 22 und `util-linux`, führen das `npm install` des Frontends aus und legen anschließend den Symlink `autorun/node_modules` automatisch an. Weitere Schritte sind nicht nötig — die Funktion ist einsatzbereit, sobald `install.sh` fertig ist.

Öffnen Sie danach das Admin-Panel, wechseln Sie auf den Reiter **Spot Reporting**, tragen Sie Ihre Identität ein, kreuzen Sie die zu dekodierenden Bänder/Betriebsarten an, aktivieren Sie die Ziele und drücken Sie **Start**. Ein Abzeichen „📶 REPORTING" erscheint im Hauptwasserfall, solange das Reporting aktiv ist. (PSK Reporter lädt gebündelt alle 5 Minuten hoch und wsprnet alle 2 Minuten, ein frisch gestarteter Daemon zeigt daher in den ersten Minuten „0 sent" — das ist normal.) Derselbe Reiter legt die UTC-Stunden fest, in denen jedes Band und jede Betriebsart läuft, und kann den Daemon nach einem Neustart oder Absturz von selbst starten — siehe [Spot Reporting](ADMIN_PANEL_SETUP.md#spot-reporting-autorun-ft8ft4js8wspr).

Danach werden zwei verschiedene Zähler angezeigt, die leicht zu verwechseln sind. Die Kacheln **SPOTS UPLOADED PER DECODER** zählen nur den aktuellen Lauf, Stop/Start setzt sie also auf null zurück; die Zahl neben dem Kontrollkästchen jedes Bands bzw. jeder Betriebsart ist der **Gesamtwert seit Beginn**, gespeichert in `autorun-totals.json` und damit über Neustarts hinweg erhalten. Beides beschreibt das [Admin-Panel-Handbuch](ADMIN_PANEL_SETUP.md), ebenso die Seite **Graphen**, die CPU-Takt, CPU-Last, Temperatur und Nutzer online über 15 Minuten bis 24 Stunden darstellt.

> **Wenn Ihre Maschine heiß läuft**, bietet das Panel außerdem einen [thermischen Schutz](ADMIN_PANEL_SETUP.md#thermal-guard), der den Server bei gefährlicher CPU-Temperatur stoppt und wieder startet, sobald sie abgekühlt ist. Seine Schwellen leitet er aus dem kritischen Grenzwert Ihrer eigenen CPU ab, es gibt also nichts zu rechnen, und er funktioniert mit jeder Start-/Stopp-Methode. Er wird mit dem Panel installiert, startet aber im reinen Protokollmodus: Er zeichnet auf, was er *getan hätte*, und ändert nichts, bis Sie ihn in den Einstellungen aktivieren. Dauerdekodierung hält eine CPU rund um die Uhr beschäftigt, daher lohnt sich nach einer Woche Autorun ein Blick in den CRASH-Reiter, um zu sehen, wie nah Ihre Maschine tatsächlich kommt.

> **Der Serverport wird automatisch erkannt.** Der Daemon greift direkt auf den `[server] port` des spectrumservers zu (Loopback + Token, unter Umgehung des Proxys). Er liest diesen Port aus der Konfigurationsdatei, mit der der laufende spectrumserver gestartet wurde, und funktioniert damit ohne Konfiguration auf jedem Port — die Zeile `[autorun] tap backend: …` in `autorun.log` zeigt, was er ermittelt hat. Lief Ihr Server beim Start des Daemons nicht oder haben Sie eine ungewöhnliche Einrichtung, legen Sie ihn in `autorun.json` fest:
> ```json
> "server": { "host": "127.0.0.1", "port": 9001 }
> ```
> Ein falscher Port zeigt sich als `504` / `tap closed 1006` in `autorun.log`, wobei `decodes` bei 0 stehen bleibt.

---

## Emulation von KiwiSDR-Clients (optional)

Seit v4.1.0 kann PhantomSDR-Plus auch das **KiwiSDR-Protokoll** beantworten, sodass Software, die für einen KiwiSDR geschrieben wurde — **AetherSDR**, `kiwiclient` und die übrigen — sich direkt mit Ihrem Empfänger verbindet, auf demselben Host und Port, den Sie ohnehin veröffentlichen. Sie ist aus, bis `[kiwi_emulation] enabled = true` in der Konfiguration steht, mit der Ihr Empfänger läuft.

Das Installationsprogramm bietet sie als Schritt 17 an; `./kiwi_install.sh` spielt sie auf einem bereits installierten Baum ein.

> **Vollständige Dokumentation: [Emulation von KiwiSDR-Clients](Aether_config.md)** — was die Brücke tut, wie man sie installiert, jeder `[kiwi_emulation]`-Schlüssel, das Verbinden eines Clients, die Lautstärke, das S-Meter, die Wasserfallrate und eine Symptomtabelle.

---

## Konfiguration

> **Mit den Stationsfragen installiert?** Dann ist alles in diesem Kapitel bereits aus Ihren Antworten erledigt — die `.toml`, `site_information.json` sowie Frequenz und Abtastrate des Startskripts. Ändern Sie sie mit `bash configure-station.sh`. Die folgenden Schritte gelten für das, was der Assistent nicht abdeckt, oder für eine von Hand eingerichtete Station.

### 1. Konfigurationsdatei auswählen

Wählen Sie die passende Konfigurationsdatei für Ihr SDR:

- `config-rtl.toml` – RTL-SDR-Sticks
- `config-rsp1a.toml` – SDRplay RSP1A
- `config-airspyhf.toml` – Airspy HF+ Discovery
- `config-fobos-hf.toml` – RigExpert Fobos SDR, HF1/HF2 Direktabtastung (0-25 MHz)
- `config-fobos.toml` – RigExpert Fobos SDR, RF-Zweig (25-6000 MHz)
- `config-rx888mk2.toml` – RX888 MK2
- `config-hackrf.toml` – HackRF One
- `config.example.hackrf.toml` – HackRF One

In diesem Beispiel verwenden wir den RTL-SDR.

### 2. Konfigurationsdatei bearbeiten

```bash
nano config-rtl.toml
```

#### Wichtige Einstellungen

```toml
[server]
port = 9001                      # Web interface port (or everything else)
html_root = "frontend/dist/"     # Frontend location
otherusers = 1                   # Show other users (1=yes, 0=no)
iq = true                        # Offer the IQ mode to listeners (true/false)
threads = 2                      # Number of server threads

[websdr]
register_online = true           # Register on sdr-list.xyz (true/false)
name = "Your WebSDR Name"        # Display name
antenna = "Your Antenna Type"    # e.g., "Vertical", "Loop", "Dipole"
grid_locator = "AB12cd"          # Your Maidenhead grid square
hostname = "your.domain.com"     # Your domain or IP address

[input]
sps = 2048000                    # Sample rate (adjust for your coverage)
fft_size = 131072                # FFT size (higher = better resolution)
brightness_offset = -10          # Waterfall brightness adjustment
frequency = 145000000            # Base frequency in Hz (145 MHz for 2m)
signal = "iq"                    # "iq" for complex, "real" for real sampling
fft_threads = 2                  # FFT processing threads
accelerator = "opencl"           # "none", "cuda", or "opencl"
audio_sps = 12000                # Audio sample rate (keep at 12000)
audio_compression = "opus"       # "flac" or "opus"
analog_smeter_offset = 0         # S-meter calibration
waterfall_size = 1024            # Waterfall FFT size
waterfall_compression = "zstd"   # Waterfall compression

[input.driver]
name = "stdin"                   # Input driver
format = "u8"                    # Sample format for RTL-SDR

[input.defaults]
frequency = 145500000            # Default tuning frequency
modulation = "FM"                # Default modulation mode
volume = 50                      # Start volume of a first-time listener, 0-100 (optional)
```

#### Richtwerte für die Abtastrate

| Abdeckung | Abtastrate | FFT-Größe |
|-----------|------------|-----------|
| 2 MHz | 2048000 | 131072 |
| 3.2 MHz | 3200000 | 131072 |
| 10 MHz | 10000000 | 1048576 |
| 30 MHz | 30000000 | 2097152 |
| 60 MHz | 60000000 | 4194304 |

### 3. Standortinformationen konfigurieren

```bash
nano frontend/site_information.json
```

Bearbeiten Sie die folgenden Felder:

```json
{
  "siteSysop": "YourCallsign",
  "siteSysopEmailAddress": "your@email.com",
  "siteGridSquare": "AB12cd",
  "siteCity": "Your City, Country",
  "siteInformation": "https://github.com/sv1btl/PhantomSDR-Plus",
  "siteHardware": "Computer specifications",
  "siteSoftware": "PhantomSDR-Plus v6.3.0",
  "siteReceiver": "Your SDR model",
  "siteAntenna": "Antenna description",
  "siteNote": "Additional information",
  "siteIP": "http://your.domain.com:9000",
  "siteSDRBaseFrequency": 0,
  "siteSDRBandwidth": 2048000,
  "siteRegion": 1,
  "siteChatEnabled": true
}
```

**IARU-Regionen:**
- **1**: Europa, Afrika, Naher Osten, Nordasien
- **2**: Amerika (Nord, Mitte, Süd), Karibik
- **3**: Asien-Pazifik, Ozeanien

### 4. Frequenzmarker anpassen (optional)

```bash
nano markers.json
```

Fügen Sie Ihre bevorzugten Frequenzen, Relaisfunkstellen und Rundfunksender hinzu. Eine Markierung, deren Betriebsart eine digitale ist, etwa `FT8` oder `APRS`, startet beim Anklicken diesen Decoder — siehe [Decoder](DECODERS.md#einen-decoder-über-eine-frequenzmarkierung-starten). Um Rundfunksender aus den Markern herauszunehmen, tragen Sie ihre Namen in `frequencylist/blacklist.txt` ein — siehe [Projektstruktur](PROJECT_STRUCTURE.md#frequenzlisten-frequencylist).

### 5. Startskript bearbeiten

```bash
nano start-rtl.sh
```

> Auf einer mit den Stationsfragen eingerichteten Station kommen Frequenz und Abtastrate aus `STATION_FREQ` und `STATION_SPS` in `station.conf`: `bash configure-station.sh` ändert sie, und der Block oben bleibt wie ausgeliefert.

Das Startskript ist ein eigenständiger Starter mit Watchdog. Bearbeiten Sie nur den Block **RECEIVER CONFIGURATION** nahe dem Anfang, damit die Empfängerargumente zu Ihrer Einrichtung passen:

```bash
# ═══ RECEIVER CONFIGURATION (the only receiver-specific part) ═══
RX_LABEL="RTL-SDR"
RX_COMM="rtl_sdr"                       # process name to monitor/kill
CONFIG="$PHANTOMDIR/config-rtl.toml"    # your .toml
FIFO="$PHANTOMDIR/rtl.fifo"
RX_ARGS="${RX_ARGS:--f 145000000 -s 2048000 -}"   # receiver args (edit these)
```

Parameter innerhalb von `RX_ARGS`:
- `-f 145000000`: Mittenfrequenz (145 MHz)
- `-s 2048000`: Abtastrate (2,048 MSPS)

`CONFIG` verweist auf Ihre `.toml`. Sie müssen sonst **nichts** im Skript ändern — die Logik für Start/Neustart/Watchdog/Protokollierung ist allgemeingültig. Sie können die Empfängerargumente auch beim Start überschreiben, ohne die Datei zu bearbeiten: `RX_ARGS="-f 145000000 -s 2048000 -" ./start-rtl.sh` (`RX888_ARGS` für `start-rx888mk2.sh`).

---

## Gerätespezifische SDR-Einrichtung

### RTL-SDR

Die Installationsskripte installieren den Treiber für Sie, mit `./setup-rtlsdr.sh` (`RTL_V4=y` für einen RTL-SDR Blog V4).

#### Konfiguration bearbeiten

```bash
nano config-rtl.toml
```

Übliche Einstellungen für den RTL-SDR:
```toml
sps = 2048000
frequency = 145000000
signal = "iq"
format = "u8"
```

### Empfänger über SoapySDR (RSP1A, Fobos, Airspy HF+)

SDRplay RSP1A, RigExpert Fobos SDR und Airspy HF+ erreichen den Server auf dieselbe Weise: ein SoapySDR-Treiber für das Gerät und `rx_sdr` (aus rx_tools), das die Samples an `spectrumserver` weiterreicht. Ein Skript pro Empfänger installiert die ganze Kette:

| Empfänger | Skript | Installer-Option | Startskript | Konfiguration |
|---|---|---|---|---|
| SDRplay RSP1A | `./setup-rsp1a.sh` | 3 | `start-rsp1a.sh` | `config-rsp1a.toml` |
| RigExpert Fobos SDR | `./setup-fobos.sh` | 5 | `start-fobos-hf.sh` (HF) / `start-fobos.sh` (RF) | `config-fobos-hf.toml` / `config-fobos.toml` |
| Airspy HF+ | `./setup-airspyhf.sh` | 6 | `start-airspyhf.sh` | `config-airspyhf.toml` |

Jedes dieser Skripte:

- installiert git, cmake, einen Compiler, libusb und **SoapySDR** aus den Paketen Ihrer Distribution — es erkennt apt, dnf, pacman und zypper und funktioniert damit auf Debian/Ubuntu, Fedora, Arch und openSUSE gleichermaßen;
- baut den Treiber des Empfängers aus den Quellen in `sdr_drivers/` (nicht von git erfasst);
- baut **rx_tools** für `rx_sdr`, sofern `rx_sdr` noch nicht installiert ist — eine Kopie dient allen Empfängern;
- installiert eine **udev-Regel** und nimmt Sie in die Gruppe `plugdev` auf, damit das Startskript nie `sudo` für das Gerät braucht. **Melden Sie sich einmal ab und wieder an**, damit die Gruppe wirksam wird;
- prüft zum Schluss, dass SoapySDR den Treiber wirklich auflistet, und bricht sonst mit einer Fehlermeldung ab.

Starten Sie sie als normaler Benutzer — sie rufen `sudo` selbst auf. Sie sind idempotent: ein erneuter Lauf aktualisiert die Treiberquellen mit `git pull` und baut neu. Das Installationsskript ruft genau diese Skripte auf; auf einer bereits installierten Station starten Sie einfach das für Ihren Empfänger. Der gemeinsame Teil steht in `setup-sdr-common.sh`, das nicht allein gestartet wird. Zwei optionale Variablen gelten für alle drei: `SDR_USER=<Name>` nimmt ein anderes Konto in `plugdev` auf, `SDR_SKIP_DEPS=1` überspringt die Paketinstallation.

Prüfen Sie bei angeschlossenem Gerät, dass der Empfänger gefunden wird:

```bash
SoapySDRUtil --find="driver=soapyMiri"   # RSP1A
SoapySDRUtil --find="driver=fobos"       # Fobos
SoapySDRUtil --find="driver=airspyhf"    # Airspy HF+
```

#### SDRplay RSP1A

`setup-rsp1a.sh` installiert den **Open-Source-Treiber**: libmirisdr-5, den per Reverse Engineering entstandenen Treiber für die Mirics-Chips MSi2500/MSi001 im RSP1 und RSP1A, mit seinem SoapySDR-Modul SoapyMiri (`driver=soapyMiri`). Er braucht keinen Hintergrunddienst und kein root. Das Skript sperrt außerdem die Kernel-Treiber `msi2500` und `msi001` in `/etc/modprobe.d/blacklist-msi2500.conf`, weil sie den RSP1A als V4L2-Radio belegen, bevor `rx_sdr` ihn öffnen kann. War das Gerät angeschlossen, während sie geladen waren, stecken Sie es einmal neu ein (oder starten Sie neu).

Die geschlossene API von SDRplay (`driver=sdrplay`, mit SoapySDRPlay und dem Dienst `sdrplay`) funktioniert weiterhin — die mitgelieferte Datei `instructions-for-rsp1a` beschreibt diese Installation. `start-rsp1a.sh` wählt selbst zwischen beiden: Hat SoapySDR den Treiber `sdrplay`, nutzt es die API und startet vorher den Dienst `sdrplay` neu, sonst libmirisdr-5. Eine auf der API eingerichtete Station läuft also unverändert weiter. Um einen Treiber zu erzwingen, starten Sie mit `RX_DRIVER=miri` oder `RX_DRIVER=sdrplay`. Der gewählte Treiber steht in `logwebsdr.txt` als `RSP1A driver: miri` oder `RSP1A driver: sdrplay`.

#### RigExpert Fobos SDR

Der Fobos liefert **immer nur einen Zweig gleichzeitig**, deshalb hat er zwei Startskripte, die sich wie jedes `start-*.sh` die Watchdog-Sperre teilen — der Start des einen beendet das andere:

- **`start-fobos-hf.sh`** — die Eingänge HF1/HF2 in Direktabtastung, 0-25 MHz, auf Port 9001. In dieser Betriebsart gibt es keinen Lokaloszillator: der ADC digitalisiert ständig 0-25 MHz (`-f 0` ist Absicht, und die Warnung *Failed to set center freq* von rx_sdr ist zu erwarten). `rx_sdr` liefert CF32 mit 50 Msps; der kleine Wandler `cf32_to_real` (von `setup-fobos.sh` aus `cf32_to_real.c` gebaut) behält den I-Kanal und skaliert ihn auf s16, daher verwendet `config-fobos-hf.toml` `signal="real"` und `format="s16"`.
- **`start-fobos.sh`** — der RF-Zweig, 25-6000 MHz, IQ, auf Port 9001. Wählen Sie das Fenster vor dem ersten Start: `-f` (Mitte) und `-s` (Abtastrate) in der Zeile `RX_ARGS` müssen zu `frequency=` und `sps=` in `config-fobos.toml` passen. Die mitgelieferten Werte (97 MHz, 20 Msps) sind nur ein Ausgangspunkt, um zu prüfen, dass es läuft.

> [!IMPORTANT]
> `config-fobos-hf.toml` wird mit `accelerator="opencl"` ausgeliefert: ein 50-Msps-Strom durch eine FFT mit 1M Bins ist so schwer wie die 60 Msps des RX888, und auf der CPU gehen Samples verloren und die Maschine wird heiß. Auf einem Rechner ohne OpenCL-Gerät startet `spectrumserver` mit dieser Einstellung nicht — setzen Sie dort `accelerator="none"`.

SoapyFobosSDR braucht zum Bauen die Header von libfobos und libfobos-sdr-agile, daher baut `setup-fobos.sh` beide, auch für die Standard-Firmware. Die Fobos-Unterstützung stammt aus einem Skript, das eine andere Station geschrieben hat, nachdem sie einen Fobos mit PhantomSDR-Plus in Betrieb genommen hatte; die HF-Werte in `config-fobos-hf.toml` sind die, die dort funktioniert haben.

#### Airspy HF+

`setup-airspyhf.sh` installiert libairspyhf aus der Distribution, wo sie paketiert ist (Debian und Ubuntu, Fedora, openSUSE), und baut sie aus den Quellen, wo nicht (Arch hat sie nur im AUR); danach baut es SoapyAirspyHF (`driver=airspyhf`). `start-airspyhf.sh` liefert 912 ksps IQ in CS16, die `config-airspyhf.toml` als `format="s16"` liest. Die mitgelieferte Datei `instructions-for-airspy` beschreibt den manuellen Weg.

### RX888 MK2

Das Installationsskript baut `rx888_stream` und installiert seine udev-Regeln für Sie.

#### rx888_stream ohne sudo ausführen (udev-Regeln)

Standardmäßig ist das Cypress-FX3-USB-Gerät des RX-888 nur für root zugänglich, sodass `rx888_stream` `sudo` bräuchte. Führen Sie das mitgelieferte Hilfsskript einmal aus, um udev-Regeln zu installieren und sich der Gruppe `plugdev` hinzuzufügen:

```bash
./setup-rx888-udev.sh          # re-runs itself with sudo automatically
```

Es schreibt `/etc/udev/rules.d/99-rx888.rules` für alle drei Cypress-FX3-Produkt-IDs (`04b4:00f1`/`00f3` Bootloader und `04b4:8613` mit geladener Firmware), lädt udev neu und legt einen stabilen Symlink `/dev/rx888` an. **Melden Sie sich ab und wieder an** (wegen der Gruppenänderung) und **stecken Sie das Gerät einmal neu an**; danach laufen `rx888_stream` — und der Starter `start-rx888mk2.sh` — ohne `sudo`. Das Skript ist idempotent und kann gefahrlos erneut ausgeführt werden. Für ein anderes Konto: `RX888_USER=<name> ./setup-rx888-udev.sh`.

#### Konfiguration bearbeiten

```bash
nano config-rx888mk2.toml
```

Übliche Einstellungen für den RX888:
```toml
sps = 60000000
frequency = 0
signal = "real"
format = "s16"
fft_size = 4194304
```

### HackRF One

Für den HackRF wird nichts gebaut: `hackrf_transfer` aus dem Paket `hackrf` Ihrer Distribution liefert die Samples direkt an `spectrumserver`. `./setup-hackrf.sh` (Installer-Option 7) installiert dieses Paket mit apt, dnf, pacman oder zypper und ergänzt eine udev-Regel und die Gruppe `plugdev`, damit `start-hackrf.sh` ohne `sudo` läuft — melden Sie sich danach einmal ab und wieder an.

```bash
./setup-hackrf.sh    # installs the hackrf package and the udev rule
hackrf_info          # with the HackRF plugged in: must list the board
```

`start-hackrf.sh` liefert jeweils ein Fenster. Wählen Sie es vor dem ersten Start: `-f` (Mitte) und `-s` (Abtastrate) in seiner Zeile `RX_ARGS` müssen zu `frequency=` und `sps=` in `config-hackrf.toml` passen. `-l` und `-g` sind die Verstärkungen von LNA (0-40 dB, 8-dB-Schritte) und VGA (0-62 dB, 2-dB-Schritte), `-a 1` schaltet den HF-Verstärker ein. Die mitgelieferten Werte (98 MHz, 20 Msps) sind nur ein Ausgangspunkt, um zu prüfen, dass es läuft.

`hackrf_transfer` schreibt **vorzeichenbehaftetes** 8-Bit-IQ, daher braucht die Konfiguration `format="s8"`. `config.example.hackrf.toml` enthielt bis September 2026 `u8`; damit ist jedes Sample um 128 verschoben und der Wasserfall zeigt nur Rauschen — prüfen Sie ältere Kopien davon.

### Mehrere Empfänger auf einem Rechner

Ein Rechner kann mehr als einen der oben genannten Empfänger gleichzeitig betreiben — etwa einen RX-888 für Kurzwelle und einen RTL-SDR für 2 m — jeden als eigenen Server, mit einer Empfängerauswahl auf der Seite. Jeder weitere Empfänger wird mit `INSTANCE=<name> ./start-<radio>.sh` gestartet und in `instances/<name>/` eingerichtet; `receivers.toml` führt sie für den Proxy und für `start-all.sh` auf. Alles Weitere steht in [Mehrere Empfänger](MULTI_RECEIVER.md). Am schnellsten fügen Sie einen Empfänger mit `./add-receiver.sh` hinzu, das die Installer am Ende anbieten: Es installiert den Treiber (`setup-rtlsdr.sh` für einen RTL-SDR, das passende `setup-*.sh` für die anderen) und schreibt den Instanzordner und `receivers.toml` für Sie.

---

## Test und Überprüfung

### 1. Testlauf

```bash
# For RTL-SDR
./start-rtl.sh
```

Damit startet der Server **im Hintergrund** (er löst sich ab und kehrt sofort zurück) und beginnt, in `logwebsdr.txt` zu protokollieren.

### 2. Auf Fehler prüfen

Das Skript protokolliert seinen Fortschritt in `logwebsdr.txt` — beobachten Sie ihn live:

```bash
tail -f logwebsdr.txt
```

Achten Sie auf:
- ✅ `Starting the initialization script of the PhantomSDR Server`
- ✅ `<receiver> running (PID …)`
- ✅ `Server started normally`
- ❌ `Server … FAILED …` oder `ERROR: receiver binary '…' not found` (korrigieren Sie die Empfängerargumente bzw. die `.toml` oder installieren Sie das Empfängerwerkzeug und führen Sie das Startskript erneut aus)

### 3. Weboberfläche aufrufen

Öffnen Sie im Browser:
```
http://localhost:9000
```

(Ersetzen Sie die Portnummer durch Ihren konfigurierten Port)

### 4. Funktion überprüfen

- Der Wasserfall sollte angezeigt werden
- Beim Klick auf Signale sollte Ton wiedergegeben werden
- Das S-Meter sollte auf Signale reagieren
- Die Nutzerzahl sollte „1" anzeigen

### 5. Von einem anderen Gerät testen

Von einem anderen Rechner in Ihrem Netzwerk:
```
http://YOUR_SERVER_IP:9000
```

### 6. Ressourcenverbrauch prüfen

```bash
# Monitor CPU usage
htop

# Monitor GPU usage (if OpenCL/CUDA enabled)
nvidia-smi  # For NVIDIA
radeontop   # For AMD

# Monitor network usage
iftop
```

### 7. Server stoppen

Der Server läuft im Hintergrund unter einem Watchdog, **Strg+C stoppt ihn also nicht** (und der Watchdog würde ihn ohnehin neu starten). Verwenden Sie das gemeinsame Stopp-Skript, das für jeden Empfänger funktioniert — es beendet zuerst den Watchdog, dann den Empfänger und `spectrumserver`:

```bash
./stop-websdr.sh
```

---

## Automatischen Start einrichten

Der einfache Weg — und das, was der Installer tut, wenn Sie *Start beim Booten* bejahen:

```bash
bash setup-autostart.sh                # das Startskript aus station.conf
bash setup-autostart.sh start-rtl.sh   # oder benennen Sie es
bash setup-autostart.sh --remove       # nicht mehr beim Booten starten
```

Es installiert `phantomsdr-receiver.service`, das Ihr Startskript beim Booten und `stop-websdr.sh` beim Herunterfahren ausführt, mit der Gruppe `plugdev`, sodass sich der USB-Empfänger öffnen lässt, ohne dass jemand angemeldet ist. Der Rest dieses Kapitels zeigt dasselbe von Hand.


---

## CPU-Überhitzungsschutz

> 📖 **Vollständiges Handbuch: [THERMAL_GUARD.md](THERMAL_GUARD.md)** — die vier Modi und was ein Sysop bei jedem tun muss, Betrieb ohne Panel, die Throttle-Stufe ohne root, Testen und Fehlersuche.

PhantomSDR-Plus bringt einen Wächter mit, der den Server stoppt, wenn die CPU eine gefährliche Temperatur erreicht, und ihn wieder startet, sobald sie abgekühlt ist. Seine Schwellen leitet er aus dem kritischen Grenzwert ab, den Ihre eigene CPU veröffentlicht, es gibt also nichts zu rechnen, und er funktioniert mit jeder Start-/Stopp-Methode.

**Wenn Sie das Admin-Panel betreiben, haben Sie ihn bereits** — er läuft im Panel und wird auf dessen Seite „Einstellungen“ konfiguriert. Siehe das [Admin-Panel-Handbuch](ADMIN_PANEL_SETUP.md#thermal-guard). Der Rest dieses Abschnitts gilt für Installationen **ohne** Panel.

## Fehlerbehebung

### Build-Fehler

#### Abhängigkeitsprobleme

```bash
# Ubuntu: Install missing dependencies
sudo apt install --fix-broken

# Fedora: Install missing dependencies
sudo dnf install <package-name>
```

#### Meson-Konfiguration schlägt fehl

```bash
# Clean and reconfigure
rm -rf build
meson setup build --buildtype=release
```

#### `meson setup` bricht mit `ModuleNotFoundError: No module named 'mesonbuild'` ab

```
Traceback (most recent call last):
  File "/home/<user>/.local/bin/meson", line 3, in <module>
    from mesonbuild.mesonmain import main
ModuleNotFoundError: No module named 'mesonbuild'
```

Am Quellbaum ist nichts falsch. Eine übrig gebliebene Installation per
`pip install --user meson` hat ein Startskript in `~/.local/bin` hinterlassen,
das im `PATH` vor `/usr/bin` steht und damit die funktionierende Kopie der Paketverwaltung verdeckt. Ein Distributions-Upgrade (etwa Ubuntu 24.04 → 26.04) stellt Python auf eine neue Version um, das alte `site-packages` mit
`mesonbuild` liegt nicht mehr im Importpfad, und das Skript stirbt, bevor es
irgendetwas tut. Dasselbe kann `ninja` passieren.

Das Installationsprogramm erkennt das, umgeht es für die Dauer des Laufs und warnt Sie dabei — reparieren Sie das System dennoch:

```bash
rm -f ~/.local/bin/meson
hash -r
meson --version        # muss eine Version ausgeben
```

Wenn Sie meson lieber weiterhin über pip installiert lassen möchten, installieren Sie es für das Python neu, das dieses System jetzt hat:

```bash
python3 -m pip install --user --force-reinstall --break-system-packages meson
```

#### `meson setup` bricht mit `Clock skew detected` ab

```
ERROR: Clock skew detected. File /home/pi/PhantomSDR-Plus/build/../meson.build has a time stamp 10392.2144s in the future.
```

Mit dem Quellbaum ist nichts verkehrt: die Systemuhr geht den Dateien hinterher. meson und ninja bauen nicht, wenn eine Eingabe neuer als die aktuelle Zeit ist, denn sie können nicht erkennen, was veraltet ist. Das passiert auf einem Raspberry Pi ohne Zelle in der RTC-Halterung — jeder Start beginnt bei der zuletzt bekannten Zeit, und ein Build vor der NTP-Synchronisierung sieht den ganzen Baum in der Zukunft datiert — und bei jedem Baum, der von einer vorgehenden Maschine entpackt oder kopiert wurde.

Stellen Sie zuerst die Uhr richtig:

```bash
timedatectl                       # stimmt die Zeit? ist NTP synchronisiert?
sudo timedatectl set-ntp true
```

Warten Sie ein paar Sekunden und starten Sie das Installationsprogramm erneut. Es prüft das vor dem Aufruf von meson und bietet an, die betroffenen Zeitstempel zurückzusetzen (`PHANTOM_FIX_CLOCK_SKEW=y|n`). Von Hand, im Quellverzeichnis:

```bash
find . -path ./build -prune -o -path ./.git -prune -o -newermt now -print0 | xargs -0r touch
```

#### Das Backend wurde gebaut, aber es gibt keine Webseite

Das Symptom ist eine Installation, die weitgehend geglückt aussieht: `build/spectrumserver` ist da, der Server startet, und der Browser bekommt nichts — weil `frontend/dist/` nie erzeugt wurde. Suchen Sie in der Ausgabe des Installationsskripts nach:

```
[vite-plugin-top-level-await] missing field `type`
    at Compiler.printSync (node_modules/@swc/core/index.js:257:29)
error during build:
   ❌ Failed: Default
```

`vite-plugin-top-level-await` verlangt `@swc/core` `^1.12.14`, daher löst ein frisches `npm install` auf 1.16.0 auf, dessen `printSync()` den Syntaxbaum ablehnt, den das Plugin ihm übergibt. Mit Ihrer Distribution hat das nichts zu tun — jedes Installationsskript pinnt jetzt die funktionierende Version, und `frontend/package.json` ebenfalls. Eine vor diesem Pin eingerichtete Maschine läuft weiter, bis ihr `node_modules` gelöscht wird; deshalb taucht das bei einer Neuinstallation scheinbar aus dem Nichts auf.

### Laufzeitfehler

#### Port bereits belegt

```bash
# Find process using port
sudo lsof -i :9000

# Kill process
sudo kill -9 <PID>
```

#### Zugriff auf das SDR verweigert

```bash
# Add user to plugdev group
sudo usermod -a -G plugdev $USER

# Reload groups (or log out and back in)
newgrp plugdev
```

Bei einem **RX-888 MkII** reicht das allein nicht — das Cypress-FX3-Gerät benötigt zusätzlich udev-Regeln. Führen Sie das mitgelieferte Hilfsskript aus (es installiert die Regeln *und* fügt Sie zu `plugdev` hinzu), melden Sie sich dann ab und wieder an und stecken Sie das Gerät neu an:

```bash
./setup-rx888-udev.sh
```

### OpenCL-Probleme

#### clinfo zeigt keine Geräte

```bash
# Verify drivers are loaded
sudo clinfo

# Check OpenCL ICD files
ls /etc/OpenCL/vendors/

# Reinstall drivers (Intel example)
sudo apt remove --purge intel-opencl-icd
sudo apt install intel-opencl-icd
```

### Netzwerkprobleme

#### Kein Zugriff von anderen Geräten

```bash
# Check firewall
sudo ufw status
sudo ufw allow 9000/tcp

# Or disable firewall temporarily for testing
sudo ufw disable

# Fedora / openSUSE (firewalld)
sudo firewall-cmd --permanent --add-port=9000/tcp
sudo firewall-cmd --add-port=9000/tcp
```

Unter Fedora und openSUSE ist die Firewall firewalld, nicht ufw, und sie ist standardmäßig aktiv. `setup_admin.sh` öffnet dort den öffentlichen Proxy-Port selbst (ebenso in ufw, wenn Sie es eingeschaltet haben); auf einer früher installierten Station führen Sie einmal `./setup_admin.sh --firewall` aus oder verwenden die `firewall-cmd`-Zeilen oben. Kommen Admin-Panel oder Proxy auf diesen Systemen nach einem Neustart nicht wieder, ist meist SELinux die Ursache: Führen Sie `./setup_admin.sh --selinux` aus (siehe die Tabelle zur Fehlerbehebung in ADMIN_PANEL_SETUP.md).

### Probleme mit dem SDR-Gerät

#### RTL-SDR nicht gefunden

```bash
# Check if device is recognized
lsusb | grep Realtek

# Test with rtl_test
rtl_test

# Try blacklisting DVB-T drivers
echo "blacklist dvb_usb_rtl28xxu" | sudo tee /etc/modprobe.d/blacklist-rtl.conf
sudo rmmod dvb_usb_rtl28xxu
```

#### SDRplay nicht gefunden

`grep "RSP1A driver" logwebsdr.txt` zeigt, welchen Treiber `start-rsp1a.sh` gewählt hat.

Mit dem offenen Treiber (libmirisdr-5, `RSP1A driver: miri`):

```bash
# The kernel's msi2500 driver must not hold the device
lsmod | grep msi2500 && sudo modprobe -r msi2500 msi001

# Test with SoapySDR
SoapySDRUtil --find="driver=soapyMiri"
```

Mit der API von SDRplay (`RSP1A driver: sdrplay`):

```bash
# Check API installation
systemctl status sdrplay

# Restart API
sudo systemctl restart sdrplay

# Test with SoapySDR
SoapySDRUtil --find="driver=sdrplay"
```

#### Fobos oder Airspy HF+ nicht gefunden

```bash
SoapySDRUtil --info | grep -i factories   # must list fobos / airspyhf
SoapySDRUtil --find="driver=fobos"         # or driver=airspyhf
id | grep plugdev                          # log out and back in if missing
```

Fehlt der Treiber in der Liste, starten Sie `./setup-fobos.sh` oder `./setup-airspyhf.sh` erneut: es bricht mit dem Grund ab, wenn der Bau oder die SoapySDR-Prüfung scheitert.

---

## PhantomSDR-Plus aktualisieren

Seit Version 4.1.0 enthält das Repository **`update.sh`** — ein Update-Werkzeug, das eine installierte Station auf den veröffentlichten Stand bringt, **ohne die Dateien anzurühren, die sie zu Ihrer Station machen**. Es ersetzt das handgeschriebene `git pull`-Skript, das frühere Ausgaben dieser Anleitung anzulegen empfahlen, und benötigt git überhaupt nicht: der veröffentlichte Baum wird als Tarball geladen und Datei für Datei mit Ihrem verglichen. Es funktioniert also gleich, ob Sie das Repository geklont, ein `update.zip` entpackt oder den Baum von einem USB-Stick kopiert haben.

### Falls Ihre Installation update.sh noch nicht hat

Ein älterer Stand enthält das Skript nicht. Holen Sie es einmal — das ist der einzige Schritt, den Sie je von Hand machen:

```bash
cd ~/PhantomSDR-Plus
curl -fLO https://raw.githubusercontent.com/sv1btl/PhantomSDR-Plus/main/update.sh
```

Von da an bringt das Werkzeug alles mit — Quellen, Frontend, Dokumentation, Installer und `update.sh` selbst.

### Aufruf

```bash
cd ~/PhantomSDR-Plus
bash update.sh
```

Es lädt den veröffentlichten Stand herunter, vergleicht ihn mit Ihrem und gibt einen Bericht aus. Dann fragt es **Update these files now?** — ENTER bedeutet *nein*, und dann ist überhaupt nichts geschrieben worden. Antworten Sie `y`, dann:

1. hält es jeden Empfänger, Admin-Panel, Proxy und Relay **dieser Installation** an (eine andere Installation auf demselben Rechner läuft weiter),
2. sichert es jede Datei, die es ersetzen wird, in einem datierten Archiv in `update-backups/`,
3. schreibt es die neuen Dateien,
4. baut es nur neu, was sich geändert hat — Server, Webseite oder beides —, ohne etwas zu fragen,
5. startet es genau das wieder, was es angehalten hat: jeden Empfänger, jeden als sich selbst (den Hauptempfänger zuerst), wie `start-all.sh`; ein Empfänger, den Sie selbst angehalten hatten, bleibt angehalten.

Drei Arten von Dateien werden unterschiedlich behandelt:

| Dateien | Was geschieht |
|---|---|
| `station.conf`, `config.toml`, `config-<empfänger>.toml`, `markers.json`, `admin_config.json`, `autorun.json`, `frontend/site_information.json`, `frontend/variant.json`, `frequencylist/`, `chat_history.txt`, die Logs, `build/`, `frontend/dist/` | **Nie angetastet**, nicht einmal in einer Frage gezeigt. Sie machen den Rechner zu *Ihrem* Empfänger. |
| `start-*.sh`, `stop-websdr.sh`, die `*.service`-Units, `install*.sh`, `recompile.sh`, `setup_admin.sh`, `proxy.py`, `admin_server.py`, `frontend/src/bands-config.js` und die anderen Dateien, die ein Sysop aus gutem Grund bearbeitet | **Aktualisiert, wenn Sie sie nie bearbeitet haben; nachgefragt, wenn doch.** |
| Alles andere | Aktualisiert. |

Jede Version bringt `update-known.txt` mit, den Fingerabdruck jeder jemals veröffentlichten Fassung jeder Datei. Eine Ihrer Dateien, die einem davon entspricht, ist einfach älter und wird ohne Frage aktualisiert — so fragt selbst ein erstes Update nur nach Dateien, die Sie wirklich geändert haben. Für jede davon wählen Sie:

```
  ❓ start-rx888mk2.sh  [K]eep mine / [u]pstream / [b]oth  (ENTER = Keep mine)
```

* **Keep mine** — Ihre Datei bleibt genau so, wie sie ist.
* **upstream** — die neue Fassung wird installiert; Ihre liegt in der Sicherung.
* **both** — die neue Fassung wird neben Ihre als `start-rx888mk2.sh.new` geschrieben, zum Zusammenführen, wann Sie möchten.

Gelöscht wird nie etwas: Dateien, die aus dem Repository verschwunden sind, werden gemeldet und nur entfernt, wenn Sie es mit `--prune` verlangen. Ein Lauf, der nichts schreibt, endet mit `0`, wenn alles aktuell ist, und mit `10`, wenn ein Update wartet — so kann ein Cron-Job mit `bash update.sh --check` Bescheid geben, wenn es etwas zu tun gibt.

Der Bericht endet mit einer Zeile zum RADE-V2-Decoder in `~/rade_c`, den `update.sh` nicht selbst aktualisiert: up to date oder *FreeDV has a newer decoder — run ./install_rade.sh*. Nach einem Update oder einem Lauf, der nichts zu tun findet, notiert `update.sh` außerdem, welche GitHub-Version die Station jetzt hat, damit das Dashboard des Admin-Panels (SYSTEM HEALTH → UPDATES) meldet, wenn es etwas Neueres gibt.

### Ein Update rückgängig machen

```bash
./update.sh --restore LAST
```

Jede Datei, die ein Update überschreibt, wird vorher gesichert, in einem datierten Archiv pro Lauf im normalen, sichtbaren Ordner `update-backups/`:

```
update-backups/phantomsdr-backup-20260923-164530.zip
```

Das Archiv enthält nur die Dateien, die dieser Lauf ersetzt hat, jede unter dem Pfad, den sie in Ihrem Baum hat. Es lässt sich also als einzelne Datei auf einen anderen Rechner kopieren, überall öffnen oder direkt über die Installation zurückentpacken. Ist `zip` nicht installiert, wird es stattdessen als `.tar.gz` geschrieben. Die drei neuesten werden behalten. Jeder dieser Befehle stellt wieder her, was ein Update ersetzt hat:

```bash
./update.sh --restore LAST
./update.sh --restore phantomsdr-backup-20260923-164530.zip
```

Jedes Archiv enthält außerdem ein eigenes `restore.sh`, für den Fall, dass `update.sh` selbst das Problem ist: Archiv entpacken und ihm Ihr Installationsverzeichnis übergeben, zum Beispiel `./restore.sh /home/pi/PhantomSDR-Plus`. Während der Wiederherstellung läuft `update.sh` aus einer Kopie außerhalb des Baums, weil es meist selbst zu den zurückgespielten Dateien gehört.

### Weitere Optionen

```bash
./update.sh --apply --yes     # fragt nie; jede von Ihnen geänderte Datei BLEIBT
./update.sh --check           # nur Bericht, nie Fragen — für Cron (10 = Update wartet)
./update.sh --from FILE|DIR   # die neue Fassung aus .zip/.tar.gz oder einem Ordner — ohne Netz
./update.sh --ref v6.3.0      # ein Tag, Branch oder Commit statt des aktuellen Standes
./update.sh --list-excludes   # zeigt die Nie-anrühren-Regeln, wie sie hier gelten
./update.sh --verbose         # listet jede Datei, nicht nur die ersten 40
```

Eigene Nie-anrühren-Regeln tragen Sie zeilenweise als Glob-Muster in `update-exclude.txt` im Wurzelverzeichnis der Installation ein.

### Wenn der Neubau auf einer sehr alten Installation scheitert

`update.sh` aktualisiert Dateien, keine Systempakete. Ist Ihr Baum so alt, dass der Bau
inzwischen Bibliotheken braucht, die Sie nicht haben, bricht `recompile.sh` mit einem Compiler- oder meson-Fehler ab. Das ist kein kaputtes Update — es fehlen die Abhängigkeiten:

```bash
./install.sh
```

Der Installer wird vom selben Lauf mit aktualisiert, und Ihre Konfiguration übersteht auch ihn.

### Ohne Internetverbindung am Empfänger

Laden Sie das ganze Repository auf einem anderen Rechner herunter (GitHub → *Code* → *Download ZIP*), bringen Sie es hinüber, und dann:

```bash
bash update.sh --from ~/PhantomSDR-Plus-main.zip
```

Alles andere läuft genau wie oben — Bericht, Frage, Sicherung, Neubau, Neustart.

### Von Hand aktualisieren

Wenn Sie ein Dateipaket lieber selbst einspielen:

```bash
cd ~
unzip -o update.zip
cd PhantomSDR-Plus
./stop-websdr.sh
cp -a ~/update/. .
chmod +x *.sh
./recompile.sh
./start-rx888mk2.sh          # oder das Startskript Ihres Empfängers
```

Sichern Sie vorher Ihre Konfiguration — `config-*.toml`, `frontend/site_information.json`,
`admin_config.json` und `markers.json` —, denn ein Dateipaket kann Ihre Änderungen nicht von
denen der Veröffentlichung unterscheiden. Genau dieses Problem löst `update.sh`.

---

## Anhang B: Konfigurationsbeispiele

### Beispiel 1: RTL-SDR für VHF/UHF

```toml
[input]
sps = 2048000
frequency = 145000000
signal = "iq"

[input.driver]
format = "u8"

[input.defaults]
frequency = 145500000
modulation = "FM"
```

### Beispiel 2: RX-888 mk2 für Kurzwelle (0-30 MHz)

Der Empfänger, den die meisten Sysops einsetzen. Dies ist ein vollständiger `[input]`-Abschnitt und kein Ausschnitt; die Werte stammen aus der mitgelieferten `config-rx888mk2.toml`.

```toml
[input]
sps = 60000000            # 0-30 MHz per Direktabtastung
fft_size = 4194304        # siehe Hinweis unten
fft_threads = 8
brightness_offset = -9    # negativer, wenn der Wasserfall schwarze Flächen zeigt
frequency = 0             # Basisband: der RX-888 tastet ab DC ab
signal = "real"           # nicht "iq" - Direktabtastung liefert einen reellen Strom
accelerator = "opencl"    # "none", wenn keine OpenCL-Laufzeit vorhanden ist
audio_sps = 12000
audio_compression = "flac"
waterfall_size = 1024
waterfall_compression = "zstd"
analog_smeter_offset = 5

[input.driver]
name = "stdin"
format = "s16"

[input.defaults]
frequency = 7120000
modulation = "LSB"
```

Gespeist wird es von `rx888_stream`, was `start-rx888mk2.sh` für Sie übernimmt:

```bash
rx888_stream -f /path/to/SDDC_FX3.img -s 60000000 -g 50 -a 0 -m low --pga -d -r -o - \
  | build/spectrumserver --config config-rx888mk2.toml
```

**Zu `fft_size`:** Bei 60 MSPS ist 4194304 die richtige Größe. 8388608 verdoppelt die Wasserfallauflösung und zugleich Speicher- und CPU-Bedarf jeder Transformation — auf den meisten Rechnern erkauft man schärfere Bins mit verlorenen Frames. Beginnen Sie mit 4194304 und gehen Sie nur höher, wenn der Server deutlich Luft hat.

### Beispiel 3: HackRF für Breitband-FM

```toml
[input]
sps = 10000000
frequency = 100900000
signal = "iq"

[input.driver]
format = "s8"

[input.defaults]
frequency = 100900000
modulation = "WBFM"
```

---

**73 de SV1BTL, 9A7AOF, F1NSK & SV2AMK**
