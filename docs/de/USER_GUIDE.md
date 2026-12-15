# PhantomSDR-Plus Benutzerhandbuch

Willkommen bei PhantomSDR-Plus! Dieses Handbuch hilft Ihnen, das Beste aus Ihrem WebSDR-Hörerlebnis herauszuholen.

---

## Inhaltsverzeichnis

1. [Einführung](#einführung)
2. [Erste Schritte](#erste-schritte)
3. [Überblick über die Oberfläche](#überblick-über-die-oberfläche)
4. [Grundlegende Bedienung](#grundlegende-bedienung)
5. [Erweiterte Funktionen](#erweiterte-funktionen)
6. [Demodulationsarten](#demodulationsarten)
7. [Digitale Decoder](#digitale-decoder)
8. [Tastenkürzel](#tastenkürzel)
9. [Lesezeichen](#lesezeichen)
10. [Nutzung auf Mobilgeräten](#nutzung-auf-mobilgeräten)
11. [Fehlerbehebung](#fehlerbehebung)

---

## Einführung

### Was ist PhantomSDR-Plus?

PhantomSDR-Plus ist ein webbasiertes Software-Defined Radio (SDR), mit dem Sie Funksignale über das Internet hören können. Auf Ihrer Seite werden weder besondere Software noch Hardware benötigt – nur ein moderner Webbrowser!

### Was können Sie hören?

Je nach Konfiguration des WebSDR können Sie Folgendes empfangen:

- **Amateurfunk**: Funkamateure weltweit
- **Rundfunkstationen**: AM-/UKW-Rundfunk, Kurzwellenrundfunk
- **Luftfahrt**: Flugsicherung, Flugfunk
- **Seefunk**: Schiff-Land-Verkehr, Seewetterdienst
- **Wettersatelliten**: NOAA, METEOR-M
- **Digitale Betriebsarten**: FT8, RTTY, PSK31 und mehr
- **Nutzfunkstationen**: Zeitzeichen, Militär, Behörden

### Systemanforderungen

- **Browser**: Chrome/Edge (empfohlen), Firefox, Safari
- **Verbindung**: Breitband-Internet (1 Mbit/s oder mehr empfohlen)
- **Audio**: funktionierende Lautsprecher oder Kopfhörer
- **Optional**: Maus mit Scrollrad zum leichteren Abstimmen

---

## Erste Schritte

### 1. Auf das WebSDR zugreifen

Öffnen Sie Ihren Browser und rufen Sie die vom Betreiber angegebene WebSDR-Adresse auf.

Beispiel: `http://websdr.example.com:9000`

### 2. Erster Seitenaufbau

Beim Laden der Seite sehen Sie:
- eine farbige Wasserfallanzeige mit der Funkaktivität
- ein Bedienfeld mit Frequenzanzeige und Schaltflächen
- ein S-Meter für die Signalstärke
- eine Anzeige der Nutzerzahl

### 3. Mit dem Hören beginnen

1. **Klicken Sie auf ein Signal** in der Wasserfallanzeige
2. **Der Ton startet automatisch**
3. **Regeln Sie die Lautstärke** über die Lautstärkeregelung des Browsers oder den Regler auf dem Bildschirm
4. **Stimmen Sie fein ab**, indem Sie genau auf das Signal klicken

---

## Überblick über die Oberfläche

### Hauptbestandteile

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

Die drei Panels unter dem Wasserfall scrollen als eine Seite; in einem schmalen Fenster stapeln sie sich, statt nebeneinander zu stehen. **RADE-v2U**, **RADE-v1L** und **RADE-v1U** sitzen auf der Überschriftenzeile *Modes* selbst, rechts davon.

In einem Browserfenster von 640 bis 1379 px Breite wird die ganze Desktop-Seite wie auf einem breiten Bildschirm gezeigt, nur passend verkleinert (etwa 92 % bei 1280 px, 73 % bei 1024 px, 50 % bei 700 px); erst in schmaleren Fenstern stapeln sich die Panels. Die Seite /mobile bleibt unverändert.

### 1. Wasserfallanzeige

Der Wasserfall ist eine visuelle Darstellung von Funksignalen:

- **Waagerechte Achse**: Frequenz
- **Senkrechte Achse**: Zeit (läuft nach unten)
- **Farben**: Signalstärke
  - **Dunkelblau/schwarz**: kein Signal (Rauschteppich)
  - **Grün/gelb**: schwache bis mittlere Signale
  - **Orange/rot**: starke Signale
  - **Weiß**: sehr starke Signale

### 2. Frequenzanzeige

Zeigt die aktuell eingestellte Frequenz in verschiedenen Formaten:
- **MHz**: 7.100.000 MHz (KW-Bänder)
- **kHz**: 14200 kHz
- **Hz**: 145500000 Hz (VHF/UHF)

### 3. S-Meter (analog oder digital)

Zeigt die Signalstärke an:
- **S1-S9**: übliche Signalstärkeskala
- **+dB**: Signale über S9 (z. B. S9+20dB)
- **Analog oder digital**: je nach Konfiguration

### 4. Betriebsartentasten

Wählen Sie die Demodulationsart:
- **AM**: Amplitudenmodulation
- **FM**: Frequenzmodulation
- **USB**: oberes Seitenband
- **LSB**: unteres Seitenband
- **CW**: Morsetelegrafie (Continuous Wave)
- **WBFM**: Breitband-FM (Rundfunk)
- **QUAM**: C-QUAM-AM-Stereo — die Beschriftung wird grün, sobald ein Stereopilot erkannt wird
- **IQ**: rohes I/Q — 12 kHz des Bandes, so wie sie ankommen, zum Aufzeichnen oder für ein anderes Programm (siehe den Abschnitt IQ weiter unten)

Neben der Überschrift **Modes** stehen die Tasten **RADE-v2U**, **RADE-v1L** und **RADE-v1U**, die RADE Digital Voice mit einem Druck starten — siehe [Digitale Decoder](#digitale-decoder). **RADE-v2U** startet RADE V2, immer in USB; **RADE-v1L** und **RADE-v1U** starten RADE v1.

### 5. Bedienfeld

Weitere Bedienelemente:
- **AGC**: automatische Verstärkungsregelung
- **NR**: Rauschminderung (spektral)
- **NB**: Störaustaster (impulsiv)
- **NS**: Grundrauschunterdrückung
- **AN**: automatische Notch
- **CTCSS**: Subton-Rauschsperre (FM). Ein Druck öffnet neben der Taste ein kleines Fenster mit *Any tone* und den 49 Standard-Subtönen (67,0–254,1 Hz); nach der Wahl zeigt die Taste den Ton an (zum Beispiel *88.5* oder *ANY*), und der Ton ist nur zu hören, solange dieser Subton empfangen wird. Die Zeile *Heard:* im Fenster zeigt, welchen Subton der Empfänger gerade auf dem Kanal hört und wie stark er ist — so lässt sich ein unbekannter Relais-Subton ablesen. Solange CTCSS eingeschaltet ist, läuft der FM-Ton 0,4 s hinter dem Empfänger her, damit die Sperre schon offen ist, wenn die ersten Worte einer Station eintreffen; mit *Any tone* kann der Anfang noch leicht abgeschnitten werden, wählen Sie daher nach Möglichkeit den genauen Subton. Ein erneuter Druck schaltet CTCSS aus; Escape oder ein Klick daneben schließt das Fenster, ohne etwas zu ändern. Lesezeichen speichern den gewählten Ton.
- **SQL**: Rauschsperre
- **AI**: KI-Rauschunterdrückung (nur Sprache)
- **Zoom**: Vergrößerungsstufe des Wasserfalls
- **Wheel Tuning Steps**: Schrittweite des Mausrads, von 10 Hz bis 12,5 kHz (12,5 kHz ist der Kanalabstand auf VHF/UHF)
- **Decoders**: Tasten, die jeden Decoder mit einem Druck starten und stoppen

### 6. Bandplan-Overlay

Farbige Balken zeigen die Frequenzzuweisungen:
- unterschiedliche Farben für unterschiedliche Funkdienste
- hilft zu erkennen, was auf welcher Frequenz zulässig ist

---

## Grundlegende Bedienung

### Auf eine Frequenz abstimmen

#### Methode 1: In den Wasserfall klicken

1. Klicken Sie direkt auf ein Signal im Wasserfall
2. Der Empfänger stimmt auf diese Frequenz ab
3. Der Ton beginnt

#### Methode 2: Frequenz eingeben

1. Klicken Sie irgendwo in den schwarzen Frequenz-/S-Meter-Kasten — überall außer auf eine Ziffer und außer auf das analoge S-Meter, dessen Klick den Stil umschaltet
2. Ein Ziffernblock öffnet sich; geben Sie die Frequenz über seine Tasten oder die Tastatur ein (`.` oder `,` als Dezimalzeichen)
3. Drücken Sie **kHz** oder **MHz**, um abzustimmen — die gedrückte Taste legt die Einheit fest; auf der Tastatur bedeutet die Eingabetaste kHz und `M` MHz

**C** löscht die Eingabe, **⌫** löscht die letzte Ziffer, und Escape oder ein Klick daneben schließt den Ziffernblock, ohne abzustimmen. In der erweiterten Mobilansicht öffnet ein Tippen auf das Frequenzfeld selbst die eigene Zifferntastatur des Telefons.

Beispiele:
- `7100` + **kHz** → 7.100 MHz
- `14.2` + **MHz** → 14.200 MHz
- `145.5` + **MHz** → 145.500 MHz

**Eine eingetippte Frequenz bringt ihr Band mit.** Der Empfänger geht in das Band, in das Sie getippt haben, so wie es dessen Bandtaste täte: Der Wasserfall zoomt auf das ganze Band, Helligkeit und Kontrast übernehmen die Einstellungen dieses Bandes, und die Betriebsart folgt dem Bandplan — Sie bleiben aber genau auf der eingetippten Frequenz. Außerhalb aller definierten Bänder ändert sich nur die Frequenz. Hat die Station einen weiteren Empfänger, der die Frequenz abdeckt — etwa `145.5` **MHz**, auf einem KW-Empfänger eingetippt —, öffnet sich stattdessen dessen Seite, schon abgestimmt und genauso eingerahmt (siehe *Einen Empfänger wählen* weiter unten).

#### Methode 3: Maus auf den Ziffern

1. Bewegen Sie den Zeiger über eine Ziffer der Frequenzanzeige — sie leuchtet auf
2. Rad nach oben oder **Linksklick** erhöht diese Ziffer um eins; Rad nach unten oder **Rechtsklick** verringert sie
3. Der Schritt ist der Stellenwert der Ziffer — 1 kHz auf der kHz-Ziffer, 100 Hz auf der ersten Nachkommastelle —, und eine Ziffer, die über 9 hinausgeht, überträgt auf die Ziffer links daneben
4. Überall sonst im schwarzen Frequenzfeld — Bandname, Betriebsartzeile, Uhr — stimmt das Rad im Abstimmschritt ab (**Shift** 1 kHz, **Alt** 10 kHz); nur das analoge S-Meter ist ausgenommen, dort rollt das Rad die Seite

#### Methode 4: Schrittschaltflächen

1. Verwenden Sie die Schaltflächen **▲** und **▼** neben der Frequenz
2. Die Schrittweite hängt von der Betriebsart ab:
   - **AM/FM**: Schritte von 1 kHz
   - **SSB**: Schritte von 100 Hz
   - **CW**: Schritte von 10 Hz

#### Methode 5: Bandschaltflächen

Eine Bandschaltfläche rahmt ihr Band — der Wasserfall zoomt auf das ganze Band, Helligkeit und Kontrast übernehmen die Einstellungen des Bandes — und stimmt auf die Frequenz ab, die Sie zuletzt in diesem Band benutzt haben, gleich wie Sie dorthin gekommen sind (Klick in den Wasserfall, die Ziffern, ein Lesezeichen, ein Chat-Link …). Beim ersten Mal geht sie auf die Vorgabefrequenz des Bandes. Ein zweiter Klick auf die bereits aktive (hervorgehobene) Bandschaltfläche vergisst die gemerkte Frequenz und geht auf die Vorgabe des Bandes. Das Gedächtnis liegt in Ihrem Browser, übersteht also ein Neuladen, und gilt nur für Sie.

### Scanner

Der Scanner führt den Empfänger über einen Bereich von Kanälen und hält beim ersten an, auf dem ein Signal liegt. Er sitzt in der Zeile **Fine Tuning (kHz)** ganz rechts:

```
7 152.0   ◀  ■  ▶  ⊘   30 dB · 4 ▾
```

| Bedienelement | Funktion |
|---------------|----------|
| **◀ ▶** | Abwärts / aufwärts suchen. Steht der Scanner auf einem Signal, setzt ein Pfeil den Suchlauf fort. |
| **■** | Anhalten. |
| **⊘** | Diesen Kanal vom Suchlauf ausschließen — für Pfeifstellen oder Dauerträger. |
| **30 dB · 4 ▾** | Die Schwelle, daneben der gerade gemessene Pegel. Öffnet die Einstellungen. |

Der Text links zeigt, was der Scanner tut: `Scanner` im Ruhezustand, die erreichte Frequenz während des Suchlaufs, `◉ 3s` während des Rücklaufzählers,
`◉ 30·22s` solange der Kanal noch belegt ist, `◉ hold`, wenn er stehen bleibt.

**Einstellungen**

- **Range** — *Scan Band* durchsucht das Band, in dem der Suchlauf beginnt;
  *Scan Visible* durchsucht genau den sichtbaren Wasserfall und folgt ihm beim
Zoomen und Verschieben.
- **Scan** — *Every channel* stimmt jeden Kanal der Reihe nach ab und hört hinein;
  *Skip empty* liest das Spektrum und springt direkt zu den Signalen.
- **Stop at** — wie weit über dem Grundrauschen des Bandes ein Kanal liegen muss,
damit der Suchlauf anhält, in dB. Das Rauschen wird laufend nachgeführt, eine Einstellung passt daher tags wie nachts. Ein leerer Kanal zeigt nicht 0 dB — beobachten Sie den Live-Wert auf der Schaltfläche und wählen Sie die Schwelle darüber.
- **Resume after** — wie lange ein Kanal ruhig bleiben muss, bevor der Suchlauf
weiterläuft. Sprechpausen starten ihn nicht neu. *Hold* bleibt stehen, bis Sie eine Taste drücken.
- **Max stay** — läuft nach dieser Zeit weiter, auch wenn das Signal noch da ist,
damit ein Dauerträger den Suchlauf nicht dauerhaft festhält.

Die Schrittweite richtet sich nach der Betriebsart — 1 kHz in SSB, 0,1 kHz in CW, 5 kHz in AM, 9 oder 10 kHz auf Mittelwelle und 9 kHz auf Langwelle — und die Haltepunkte liegen im Kanalraster. Der Suchlauf bleibt in seinem Bereich und innerhalb dessen, was der Empfänger abstimmen kann; an einer Grenze läuft er am anderen Ende weiter.

Einstellungen und ausgeschlossene Kanäle merkt sich Ihr Browser.


### Demodulationsart auswählen

Wählen Sie die zum Signal passende Betriebsart:

**Für Sprechfunk:**
- **AM**: Luftfahrt, AM-Rundfunk, teils Amateurfunk
- **FM**: VHF-/UHF-Relaisfunkstellen, UKW-Rundfunk
- **USB**: KW-Amateurfunk (20 m, 17 m, 15 m, 12 m, 10 m)
- **LSB**: KW-Amateurfunk (160 m, 80 m, 40 m, 30 m)

**Für Daten/Digital:**
- **USB**: die meisten digitalen Betriebsarten (FT8, PSK31, RTTY)
- **LSB**: einige digitale Betriebsarten auf den unteren KW-Bändern

**Für Morsetelegrafie:**
- **CW**: Telegrafie-/Morsesignale

### Lautstärke einstellen

- **Regler auf dem Bildschirm**: Lautstärkeregler ziehen. 0 % ist Stille; unter 50 % sinkt der Pegel gleichmäßig in feinen Schritten, ab 50 % ist jeder Schritt 0,4 dB. Die Seite merkt sich, wo Sie den Regler gelassen haben, auf der Desktop-Seite und auf /mobile; beim ersten Besuch beginnt er dort, wo der Sysop ihn eingestellt hat (50 %, sofern nicht anders eingestellt).
- **Browser-Lautstärke**: Mediensteuerung des Browsers verwenden
- **Systemlautstärke**: Lautstärke des Computers anpassen
- **Tastatur**: Tasten + und - verwenden (sofern unterstützt)

### Das S-Meter nutzen

Das S-Meter zeigt die Signalstärke:

- **S0-S3**: sehr schwaches Signal, schwer aufzunehmen
- **S4-S6**: schwaches bis mittleres Signal
- **S7-S9**: gutes bis starkes Signal
- **S9+**: außerordentlich starkes Signal

**Tipp**: Für die beste Tonqualität stimmen Sie auf Signale ab, die S7 oder mehr anzeigen.

**Das Skalenbild wechseln**: Klicken Sie beim analogen Instrument (Zeiger) auf das Instrument selbst — oder wählen Sie es an und drücken Sie Enter oder die Leertaste —, um drei Hintergründe durchzuschalten: dunkles gebürstetes Metall, ein helles blassgraues Zifferblatt und ein warmes Bernstein-Zifferblatt im Vintage-Stil. Ihr Browser merkt sich die Wahl, sie ist also nach einem Neuladen oder Neustart noch da. Sie gilt pro Browser und pro Adresse: Der Aufruf des Empfängers über den Hostnamen und über die IP ergibt zwei getrennte Einstellungen, und ein privates Fenster startet immer mit der Standardeinstellung der Seite. Im hellen Design (siehe *Helles Design*) zeigt das Instrument sein helles Zifferblatt; jedes Design merkt sich sein eigenes Zifferblatt, ein Klick dort ändert also nur das Zifferblatt des hellen Designs.

**Oberhalb von 30 MHz** folgt das S-Meter dem VHF-Standard der IARU Region 1: S9 liegt dort bei −93 dBm statt −73 dBm auf Kurzwelle, weiterhin sechs dB je S-Stufe. Zeiger und Balken stellen sich mit der eingestellten Frequenz von selbst um; die Werte in dBm und dBµV zeigen immer den gemessenen Pegel. Manche Stationen stellen ihre VHF/UHF-Empfänger außerdem so ein, dass die Instrumente **auf einem leeren Kanal auf 0 ruhen**, wie bei einem VHF/UHF-Funkgerät: Oberhalb von 60 MHz schlagen Zeiger und Balken dann erst aus, wenn ein Signal aus dem Rauschen heraustritt. Die Werte in dBm, dBµV, SNR und NF zeigen immer die echten Werte.

### Feldstärke-Verlauf

**Video** unter **Recording Options** zeichnet Spektrum und Wasserfall zusammen mit dem Ton auf (**Area** wählt einen Ausschnitt davon). Ein Balken unten im Bild zeigt Frequenz, Betriebsart und Uhrzeit, und die eingestellte Frequenz ist mit denselben gelben Linien markiert wie der Abstimmbalken auf dem Bildschirm: gepunktete gelbe Linien auf der Frequenz und an den Rändern des Durchlassbereichs sowie die Klammer oben über dem Wasserfall.

Unter **Recording Options** zeichnet die Schaltfläche **Plotter** neben Audio, Video und Area die Anzeige des S-Meters als laufende Kurve — praktisch, um Fading zu beobachten, zwei Antennen oder Sender zu vergleichen oder zu sehen, wann ein Band aufgeht. Jeder Klick schaltet **Off → Fast → Medium → Slow**: die Kurve zeigt die letzten 10, 30 oder 60 Sekunden, der neueste Wert rechts, und Ihr Browser merkt sich die Wahl. Sie zeigt denselben dBm-Wert wie das digitale S-Meter, 20-mal pro Sekunde; die linke Skala in S-Stufen (über 30 MHz die VHF-Skala), die rechte in dBm, und der Bereich folgt dem Signal von selbst. Die obere Zeile zeigt den aktuellen Wert und das Maximum (**pk**) des gezeigten Zeitraums, das auch als rote gestrichelte Linie erscheint; eine gelbe Linie mit der neuen Frequenz markiert jedes Umstimmen. Oben rechts hält **❚❚** die Kurve an (**▶** setzt fort), und **PNG** speichert sie als Bild, `PhantomSDR_signal_<UTC>_<kHz>kHz.png`. Ausgeschaltet kostet sie nichts.

### Einen Empfänger wählen

Manche Stationen betreiben mehr als einen Empfänger — zum Beispiel einen für Kurzwelle und einen für das 2-m-Band. Sie zeigen im Seitenkopf eine Zeile *Receivers:* mit einer Schaltfläche pro Empfänger; der, auf dem Sie gerade sind, erscheint gelb. Ein Druck auf eine andere Schaltfläche öffnet die Seite dieses Empfängers, mit eigenem Wasserfall, eigenen Bändern, Chat und eigener Hörerliste. Auf der Seite /mobile sitzen dieselben Schaltflächen in der oberen Leiste. Eine Station mit nur einem Empfänger zeigt keine solche Zeile.

**Ohne Neuladen der Seite.** Der Wechsel zu einem anderen Empfänger — über seine Taste, einen Klick auf seinen Show-All-Streifen oder eine Frequenz, die nur er abdeckt — geschieht in derselben Seite, in Sekundenbruchteilen: Die Seite bleibt, wo sie auf dem Bildschirm war, der Ton läuft weiter, ohne einen Klick zu verlangen, und die Adresse ändert sich, sodass auch die Zurück- und Vorwärts-Tasten des Browsers den Empfänger wechseln. Die Seite /mobile und die Desktop-App laden die Seite weiterhin neu. Wer das überall möchte, öffnet die Seite mit `?rxswitch=reload` am Ende der Adresse; `?rxswitch=inplace` bringt den schnellen Wechsel zurück.

**Show All.** Hinter den Empfänger-Tasten steht ein Kästchen **Show All**. Ist es angehakt, erscheint jeder andere Empfänger der Station unter Ihrem Wasserfall — sein Spektrum und sein Wasserfall, mit eigenen Markern und eigener Frequenzskala, die neueste Zeile oben. Mit der Maus darüber lesen Sie Frequenz und nächsten Marker ab; ein Klick öffnet diesen Empfänger dort, im selben Tab: auf einem Marker in dessen Betriebsart, anderswo in der Betriebsart des Bandplans. Das Kästchen merkt sich Ihr Browser; es ist aus, bis Sie es anhaken, denn jeder Streifen ist ein weiterer Wasserfall-Datenstrom (etwa 10 KB/s).

**Die verlassene Ansicht bleibt erhalten.** Wenn Sie die Seite eines Empfängers verlassen, werden Zoom, Helligkeit, Kontrast, Betriebsart und Frequenz gespeichert. Sein Streifen auf der anderen Seite zeigt dann genau diesen Teil des Bandes, mit einem kleinen grünen ▼ an der zuletzt eingestellten Frequenz; die Taste im Kopf des Streifens zeigt diesen Bereich und **Full span** — drücken Sie sie für den ganzen Bereich des Empfängers und **Last view**, um zurückzukehren. Ein Klick auf eine Frequenz in dieser Ansicht öffnet den Empfänger wieder genau so, mit demselben Zoom, denselben Pegeln und derselben Betriebsart, statt mit seinem ganzen Bereich.

**Ein Band im Streifen wählen.** Deckt der andere Empfänger mehr als ein Band ab — der KW-Empfänger von der 2-m-Seite aus —, zeigt der Kopf des Streifens statt dieser Taste eine Auswahlliste: **Last view**, **Full span** und jedes Band dieses Empfängers, dieselben Bänder wie seine Bandschaltflächen. Wählen Sie ein Band, zeigt der Streifen es so wie diese Bandschaltfläche, von Rand zu Rand mit Helligkeit und Kontrast des Bandes; ein Klick auf den Streifen öffnet dann diesen Empfänger auf dieses Band gerahmt, abgestimmt auf die angeklickte Frequenz. Die Wahl wird in Ihrem Browser gespeichert, für jeden Empfänger getrennt. Ein Empfänger mit nur einem Band, etwa 2 m, behält die Taste.

**Von selbst der richtige Empfänger.** Eine Frequenz, die dieser Empfänger nicht abdeckt, ein anderer Empfänger der Station aber schon — eingetippt, aus einem Link, einem Lesezeichen, einem DX-Spot, einer Chatnachricht oder dem Etikett eines anderen Hörers —, öffnet die Seite jenes Empfängers, dort abgestimmt. Mausrad und Ziffernschritte wechseln nie den Empfänger, ebenso wenig ein über CAT verbundener Transceiver.

### EiBi-Sendeplan

Die Schaltfläche **EiBi** in der Zeile Frequency Search, nach **SW**, öffnet ein Fenster, das den EiBi-Sendeplan durchsucht: die weltweite Liste der Lang-, Mittel- und Kurzwellensender und Utility-Stationen von Eike Bierwirth ([eibispace.de](http://www.eibispace.de/dx/)), die Datenbank, auf der shortwave.live aufbaut. Die Station hält sie selbst aktuell.

**Suchen.** Setzen Sie beliebige Filter; die Liste folgt jeder Änderung.

- **Station**: Teil eines Namens eintippen; passende Namen werden beim Tippen vorgeschlagen.
- **Language**, **Target area**, **Station country**, **Transmitter in**: aus den Listen wählen (Sprache, Zielgebiet, Land der Station, Land des Senders).
- **Band**: Langwelle, Mittelwelle, die ganze Kurzwelle, ein Rundfunkband von 120 m bis 11 m oder VLF/LF.
- **Frequency (kHz, ±2)**: alles bis 2 kHz daneben; **dial** setzt die eingestellte Frequenz ein.
- **Time (UTC)**: *Any time* (jederzeit), *On air now* (jetzt auf Sendung) oder *On air at* zu einer eingegebenen Zeit (**now** setzt die aktuelle UTC-Zeit ein).
- **Today only** blendet aus, was heute (Wochentag oder Datum) nicht gesendet wird. **Receivable here** blendet Frequenzen aus, die dieser Empfänger nicht abdeckt.

Gerade sendende Stationen sind grün. Ein Klick auf eine Spaltenüberschrift sortiert danach; mit der Maus über einer Zeile sehen Sie alle Angaben: Senderstandort, Gültigkeitsdaten, wann die Station zuletzt gehört wurde. **Reset** setzt die Filter zurück. Das Fenster merkt sich Ihre Filter in Ihrem Browser.

**Abstimmen.** Klicken Sie auf eine Zeile. Der Empfänger stellt die Station in der Betriebsart der Spalte **Mode** ein: AM für Rundfunk, USB oder LSB für Sprechfunk von Utility-Stationen (Volmet, Küstenfunkstellen, Marine), CW für Morsestationen. Eine Betriebsart in Bernstein (FAX, HFDL, DRM, NAVTEX, RTTY-WX und CW) startet zusätzlich ihren Decoder, genau wie ein Decoder-Marker im Wasserfall; eine CW-Zeile öffnet den CW-Decoder. Der Wasserfall zoomt auf 100 kHz um die Station, und ein roter Marker mit dem Stationsnamen in Gelb zeigt, was Sie gerade hören; er verschwindet, sobald Sie mehr als 200 Hz davon weg abstimmen. Eine Station außerhalb des Bereichs dieses Empfängers öffnet den Empfänger, der sie abdeckt, sofern die Station einen hat. Die angeklickte Zeile wird in der Liste rot, solange Sie auf dieser Station bleiben.

**Show on waterfall** zeigt die Ergebnisse als Marker mit dünnem grünem Rahmen und grüner Schrift im Wasserfall (beim Hineinzoomen, wie die anderen Marker). Sie bleiben nach dem Schließen des Fensters stehen, bis Sie das Häkchen entfernen oder die Seite neu laden. Ein Klick auf einen stimmt ihn ab wie eine Zeile, und seine Zeile wird in der Liste rot.

**Hide HFCC markers** blendet die gelben Marker aus dem HFCC-Sendeplan aus, sodass nur die EiBi-Marker zu sehen sind. Ihre eigenen Marker und die Decoder-Marker bleiben. Die Einstellung bleibt nach dem Schließen des Fensters erhalten und wird in Ihrem Browser gespeichert; Häkchen entfernen bringt sie zurück.

Das Fenster öffnet sich in der Mitte des Bildschirms und lässt sich an seinem Titel verschieben. **Esc**, **✕**, die Schaltfläche **EiBi** oder ein Klick irgendwo außerhalb schließt es.

> Die Betriebsart jeder Zeile wird aus den Angaben von EiBi zur Station abgeleitet, einige können also falsch sein. Die gelben Marker im Wasserfall stammen aus einer eigenen Liste (HFCC); dieses Fenster kann sie ausblenden, ändert sie aber nie.

---

## Erweiterte Funktionen

### Automatische Verstärkungsregelung (AGC)

Die AGC hält den Ton auf gleichmäßigem Pegel. Die vier Tasten arbeiten wie der AGC-Schalter eines Transceivers: Alle vier ergeben dieselbe Lautstärke und unterscheiden sich nur darin, wie schnell die Verstärkung wieder ansteigt, wenn ein Signal schwächer wird oder verschwindet.

- **Auto**: die empfängereigene AGC, getrennt abgestimmt für SSB, AM und C-QUAM. Das ist die Voreinstellung.
- **Fast**: keine Haltezeit; die Verstärkung erholt sich in etwa 0,3 s. Zwischen den Worten kommt das Rauschen hoch, schnelles Fading wird eng verfolgt. Gut für CW und um eine schwache Station zwischen starken herauszuhören.
- **Medium**: hält 0,25 s, erholt sich dann in etwa 1,2 s. Eine gute Alltagseinstellung für SSB.
- **Slow**: hält 1 s, erholt sich dann in etwa 3 s. Der Hintergrund bleibt zwischen Worten und Durchgängen unten; eine schwache Station direkt nach einer starken klingt einige Sekunden lang leiser.

**In AM und QUAM** folgt die AGC dem Träger der Station statt dem Ton, wie bei einem AM-Empfänger: Die Verstärkung bleibt in den Pausen eines Programms stehen, das Rauschen schwillt also nicht zwischen den Wörtern an, und die Station behält ihre eigene Dynamik. Die Tasten bestimmen hier, wie schnell sich die Verstärkung nach einem Fading erholt: Fast 0,1 s, Auto und Medium 0,3 s, Slow 1 s. Zwischen den Stationen — auf einem leeren Kanal oder bei einem fernen, im Rauschen versunkenen Träger — hören Sie ein leises, gleichmäßiges Rauschen etwa 10–14 dB unter den Stationen, und das Weiterschalten von Kanal zu Kanal gleitet wie bei einem analogen Radio, ohne Lücken. **In FM** ist die Verstärkung fest und der Pegel wird vom Hub bestimmt: Ein lauter Sprecher klingt lauter als ein leiser, und in den Pausen pumpt nichts; ohne Signal hören Sie das übliche FM-Rauschen, bis die Rauschsperre schließt.

**Solange ein Decoder geöffnet ist**, wird die AGC auf Slow gehalten, egal welche Taste gewählt ist: Der Decoder hört denselben Ton wie Sie und braucht eine gleichmäßige Verstärkung. Neben der AGC-Überschrift erscheint der kleine Hinweis **Slow (decoder)**, und Ihre eigene Wahl kehrt zurück, sobald der letzte Decoder geschlossen ist.

**Empfehlung**: Beginnen Sie mit „Fast" für AM und „Slow" für SSB.

### Die vier Rauschregler

NR, NB, NS und AN sind getrennte Ein/Aus-Schalter, die jeweils eine andere Art von Störung angehen. Sie sind unabhängig voneinander — einer schaltet keinen anderen mit ein — und lassen sich beliebig kombinieren.

Keiner von ihnen erreicht die Decoder: FT8, CW, WSPR, SSTV, FAX, NAVTEX, RTTY/PSK31/Olivia/Packet/APRS und der QRSS-Grabber lesen das Audio *vor* diesen Filtern. Sie können sie also rein nach Gehör einstellen, ohne zu beeinflussen, was decodiert wird. Siehe das [Decoder-Handbuch](DECODERS.md#14-allgemeine-tipps).

### Rauschminderung (NR)

Spektrale Rauschminderung. Sie schätzt den Rauschpegel in jedem Teil des Audiospektrums und dreht diese Anteile herunter; was über dem Rauschen steht, bleibt unangetastet.

**Verwenden, wenn**: Sie gleichmäßiges Zischen oder weißes Rauschen hinter dem
Signal hören.

Dauertöne — eine CW-Note, ein Träger — werden als Signal erkannt und geschützt. NR frisst also kein CW-Signal, wie es ein naives Filter täte. Typische Wirkung: 10–12 dB weniger Rauschen in den Sprechpausen. Die Sprache selbst verliert bei starken Signalen deutlich unter 1 dB und bei sehr schwachen einige dB, die aber trotzdem verständlicher bleiben als ohne NR.

### Störaustaster (NB)

Entfernt Impulsstörungen: Knacken, Knallen, atmosphärische Entladungen, Zünd- und Netzstörungen. Er beobachtet die Audio-Hüllkurve und schweigt nur die Abtastwerte still, die weit darüber ausschlagen — etwa eine Millisekunde je Knall, mit weichen Flanken, damit die Austastung nicht selbst knackt.

**Verwenden, wenn**: Sie Knacken von Stromleitungen, Motoren, Gewittern oder
Fahrzeugzündungen hören.

Die Netzbrumm-Notches bei 50 Hz und 60 Hz folgen dieser Taste.

### Grundrauschunterdrückung (NS)

Misst über mehrere Sekunden das Grundrauschen des Bandes und senkt alles ab, was auf diesem Pegel liegt — bei hohen Tonfrequenzen stärker als bei tiefen. Wo NR von Moment zu Moment reagiert, ist NS die langsame, ruhige Hand: Sie senkt das Bandrauschen, ohne den Klang des Signals selbst zu verändern.

**Verwenden, wenn**: Das Band ruhig, aber zischig ist und Sie das Rauschen
absenken wollen, ohne den „Unterwasser"-Klang aggressiver NR.

Nur in USB, LSB und AM aktiv — CW, FM und die digitalen Betriebsarten bleiben unberührt. Bei jedem Frequenz- oder Modewechsel wird neu gemessen; das ist nach wenigen Sekunden eingeschwungen.

### Automatische Notch (AN)

Findet und entfernt selbsttätig Dauertöne — Heterodyne, Träger, Pfeifstellen — ohne dass Sie ein Notchfilter von Hand setzen müssen. Sie passt sich laufend an, kann also mehrere Töne gleichzeitig entfernen und bleibt auch an einem driftenden Ton hängen.

**Verwenden, wenn**: Sie einen Pfeifton über dem gewünschten Signal hören.

In CW abgeschaltet, denn dort *ist* das Nutzsignal ein Dauerton.

**Hinweis zur Verzögerung**: NR und NS fügen im eingeschalteten Zustand je rund
40 ms Audioverzögerung hinzu (beide zusammen etwa 80 ms). NB und AN fügen keine hinzu. Das betrifft nur das Hören, nie die Decoder.

### Automatische Rauschsperre (SQL)

Schaltet den Ton stumm, wenn kein Signal anliegt:

- **Off**: immer hörbar (Rauschen zu hören)
- **Auto**: Schwelle wird automatisch gesetzt
- **Manual**: Schwelle manuell einstellen

**Verwenden, wenn**: Sie eine Frequenz auf Aktivität überwachen.

**In FM schaltet sich die Rauschsperre selbst ein.** Mit FM leuchtet SQ auf, die Schwelle 2 dB über dem Rauschen des Kanals, so wie SQ sie auf einem leeren Kanal setzt. Ist schon eine Station auf der Frequenz, bleibt SQ offen, bis der Kanal ruhig wird, und setzt dann die Schwelle, damit nichts abgeschnitten wird, was Sie gerade hören. Eine andere Betriebsart schaltet sie wieder aus, außer Sie haben SQ inzwischen gedrückt oder den Regler bewegt. Die vereinfachte Seite /mobile macht es genauso; ohne Wasserfall erkennt sie einen leeren Kanal am FM-Rauschen, das sie hört.

Solange SQ aus ist, wird die Schwellenzahl neben dem Schieberegler grau angezeigt.

### KI-Rauschunterdrückung (AI)

Die Taste **AI** mit einem Stärkeregler daneben sitzt im Bereich Audio & Buffer direkt unter SQ. Auf der Seite /mobile befindet sie sich im Reiter Audio unter Squelch. Sie entfernt Bandrauschen aus Sprache mit RNNoise, einem kleinen, auf Sprache trainierten neuronalen Netz.

Alles geschieht in Ihrem eigenen Browser: Nichts wird an einen fremden Server geschickt, es gibt kein Konto, und der Empfänger hat keine zusätzliche Arbeit.

- **Ein/Aus**: **AI** anklicken; die Taste wird blau. Beim ersten Klick wird das Modul geladen (etwa 1,3 MB), und die Taste pulsiert, solange es lädt.
- **Stärke**: Der Regler bestimmt, wie stark sie wirkt, während jemand spricht — niedrigere Werte behalten mehr vom ursprünglichen Klang. Das obere Ende der Skala ist absichtlich weicher als ein voller Schnitt, damit die Sprache selbst bei 100 % nicht beschädigt wird; 100 % reinigt trotzdem mehr als 50 %. Zwischen den Wörtern arbeitet sie von sich aus stärker, sodass das Rauschen dort weiter sinkt. Voreinstellung ist 50 %. Sie können den Wert auch bei ausgeschalteter KI setzen.
- **Statusanzeige**: Die Anzeige AI unter der Frequenz leuchtet cyan, solange AI arbeitet, und erscheint halb abgedunkelt, wenn AI eingeschaltet ist, die aktuelle Betriebsart aber keine Sprachbetriebsart ist.

**Verwenden, wenn**: Sie SSB- oder AM-Sprache auf einem verrauschten Band hören. Das Rauschen zwischen den Worten sinkt bei der Voreinstellung 50 % typisch um etwa 10 dB, bei 100 % um mehr, bis etwa 20 dB, während die Sprache ihren Pegel behält.

Nur Sprachbetriebsarten — USB, LSB, AM und SAM. In CW, FM, den Datenbetriebsarten und C-QUAM läuft der Ton unverändert durch, weil das Netz einen CW-Ton oder Musik als Rauschen behandelt. Wie die vier Rauschregler erreicht sie nie die Decoder. Bei schwachen Stationen (unter etwa +6 dB SNR) misst sie den Signal-Rausch-Abstand selbst und glättet ihre Entscheidungen stärker, damit die Sprache nicht den blubbernden, „wässrigen“ Klang annimmt, den ein solches Filter erzeugen kann; starke Stationen werden genau wie bisher verarbeitet. Klingt ein sehr schwaches Signal trotzdem bearbeitet, senken Sie den Regler. Sie fügt etwa 50 ms Tonverzögerung hinzu.

### Audiopuffer und Verzögerung

Der Ton erreicht den Browser in kleinen Paketen, bei einem typischen Empfänger je 35 ms, und der Browser hält ein wenig davon vorrätig, damit ein verspätetes Paket keine Lücke verursacht. Dieser Vorrat ist der **Puffer**, und er macht den größten Teil der Verzögerung zwischen Empfänger und Lautsprecher aus.

- **Desktop**: Im Bereich Audio & Buffer erhöht die Taste mit dem Netzwerksymbol den Puffer pro Klick um eine Stufe (sie wird oberhalb der niedrigsten Stufe grün), und der Schieberegler daneben wählt direkt eine Stufe von 1 bis 6. Die niedrigste Stufe passt zu einer Kabelverbindung; Telefone beginnen auf Stufe 2.
- **/mobile**: Die Taste **BUF** und der Regler **Buffer** im Reiter Audio tun dasselbe.

Bricht der Ton ab, erhöhen Sie den Puffer um eine Stufe. Auf einem Telefon im heimischen WLAN beträgt die Verzögerung vom Empfänger bis zum Lautsprecher typisch etwa 100–150 ms; das Netz zwischen Ihnen und dem Empfänger kommt hinzu.

### Ihr Name oder Rufzeichen

Neben **Open Additional Info** steht ein Feld für Ihren Namen oder Ihr Rufzeichen: höchstens 10 Zeichen und keine Leerzeichen, wie bei einem WebSDR. Tippen Sie ihn ein und drücken Sie **Save** (oder Enter); mit **Edit** ändern Sie ihn später. Ihr Browser merkt ihn sich, auch wenn Sie zu den anderen Empfängern der Station wechseln. Lassen Sie das Feld leer, bleiben Sie anonym: im Chat als *anonymous* mit einer Zahl, überall sonst nur mit Ihrem Standort. Auf dem Telefon steht dasselbe Feld über der Frequenzanzeige.

Ihr Name erscheint im Fenster **Users**, in Ihren Chat-Zeilen und auf der Beschriftung, die die anderen Hörer unter ihrem Wasserfall sehen — Ihr Name und danach Ihr Standort, zum Beispiel `SV1BTL-Athens`. Ihre eigene Position ist der gelbe ★ mit Ihrem Namen daneben. Fahren Sie mit der Maus über die Beschriftung eines anderen Hörers, um Frequenz und Betriebsart zu sehen, auf die er eingestellt ist; ein Klick stimmt dorthin ab.

Wie bei einem WebSDR wird keinem Hörer die IP-Adresse eines anderen gezeigt — weder im Fenster Users noch in der Nutzerstatistik, die Besucher über einen anonymen Code zählt.

Das Fenster Users zeigt außerdem, welchen Decoder jeder Hörer gerade nutzt — FT8, CW, DRM, HFDL usw. — als kleine grüne Marke hinter der Betriebsart, und die Nutzerstatistik hat ein Feld **Decoder Popularity**: wie viele Sitzungen welchen Decoder benutzt haben. Im Users-Fenster, das von der Empfängerseite aus geöffnet wurde, stellt **Tune** neben einem Hörer Sie auf das ein, was er hört: dieselbe Frequenz und Betriebsart, seine Filterbandbreite und seinen Decoder — für Sie gestartet, oder Ihrer gestoppt, wenn er keinen verwendet. Danach wird das Band gerahmt wie mit **To Band**: Der Wasserfall zeigt das ganze Band, in dem er sich befindet, mit Helligkeit, Kontrast und Abstimmschritt dieses Bandes.

### Helles Design

Die Schaltfläche **☀️** direkt nach **Open Additional Info** schaltet die Seite auf ein helles Design um; auf der hellen Seite zeigt sie einen Mond und schaltet zurück. Bedienfelder, Schaltflächen, Decoder-Fenster und Pop-up-Fenster werden hellgrau, in den Grautönen des hellen Zifferblatts des analogen S-Meters — und das Instrument selbst zeigt dieses Zifferblatt. Die Anzeigen bleiben bewusst dunkel, wie die Anzeigen eines echten Empfängers: Wasserfall und Spektrum, das Frequenzfeld, die Textfenster der Decoder, der DX-Cluster und die EiBi-Tabelle. Auch das Hintergrundbild der Station bleibt. Voreingestellt ist das dunkle Design; Ihr Browser merkt sich Ihre Wahl.

### Ausbreitung auf den Bändern

Unter **Open Additional Info**, neben *Current band propagation and statistics:*, öffnet die Schaltfläche **🌐 Propagation** eine Seite mit den Bandbedingungen für den Standort dieses Empfängers. Sie bewertet jedes Band von 160 m bis 6 m als Good, Fair, Poor oder Closed, für fünf Entfernungen (bis 300 km, 300–1000 km, 1000–2000 km, 2000–3000 km und DX über 3000 km). Die Bewertung stützt sich auf die aktuellen Messungen der nächstgelegenen Ionosonden (foF2 und MUF), den Sonnenstand und die Sonnen- und Erdmagnetfelddaten (Solarflux, Kp, Röntgenstrahlung, Sonnenwind). Die Karte ist ein Globus mit der Station in der Mitte: Ziehen dreht ihn, Ziehen mit der rechten Maustaste (oder Strg + Ziehen) neigt ihn, und **2D / 3D** wechselt zu einer flachen Karte. Seine **Band-Reichweite**-Ringe zeigen für jedes offene Band einen gestrichelten Ring, wo seine tote Zone endet, und einen durchgezogenen Ring bei seiner größten Reichweite; die Legende unter der Karte nennt die Spanne jedes Bandes, und ein Klick auf ein Band zeigt nur dessen offenen Bereich, abgestuft nach Good / Fair / Poor. Der Globus zeigt außerdem die MUF- und foF2-Linien, Tag und Nacht mit der Greyline und jede gerade meldende Ionosonde weltweit — hell die hier verwendeten. Die Ebenenschalter in seiner Ecke schalten jedes davon ein und aus. Die Ringe folgen der Ionosphäre Richtung für Richtung — wo der Weg reflektiert wird, die Sonne dort, das Polarlichtoval —, daher reicht ein Band meist in eine Richtung weiter als in eine andere; die Tabelle oben ist der Blick senkrecht nach oben. Der Globus braucht einen Browser mit WebGL2. Die Seite aktualisiert sich alle 10 Minuten. Sie ist eine Schätzung für Verbindungen von diesem Empfänger aus, keine Aufzeichnung dessen, was gerade gehört wird.

### Chat

Hat der Betreiber den Chat aktiviert, hat er auf der Desktop-Seite einen eigenen Bereich und auf /mobile einen Reiter **Chat**. Schreiben Sie Ihre Nachricht und senden Sie sie: Sie geht unter dem Namen aus Ihrem Namensfeld hinaus (siehe oben) oder als *anonymous* mit einer Zahl.

Um auf eine bestimmte Nachricht zu antworten, klicken Sie auf **↪ Reply** neben ihrer Uhrzeit. Eine Zeile über dem Eingabefeld zeigt, wem und worauf Sie antworten; schreiben und senden Sie wie gewohnt, oder drücken Sie ✕ bzw. Esc zum Abbrechen. Die Antwort erscheint eingerückt unter der beantworteten Nachricht, mit einer kurzen Zitatzeile. Eine Antwort auf eine Antwort gehört zum selben Faden. Der Server behält die letzten 20 Nachrichten; ist das Original schon aus diesem Verlauf verschwunden, zeigt eine Antwort nur Name und Uhrzeit dessen, worauf sie antwortet.

Eine Frequenz in einer Nachricht ist ein Link: Ein Klick stimmt dorthin ab, in der mitgegebenen Betriebsart. Das Band wird gerahmt wie mit **To Band** — der Wasserfall zeigt das ganze Band mit Helligkeit und Kontrast dieses Bandes —, und die Bandschaltfläche leuchtet auf.

### Zoomfunktion

Vergrößert die Wasserfallanzeige:

Der **Zoom**-Regler hat 20 Stufen, angezeigt als ×1 bis ×20 (die Stufe, keine Vergrößerung). ×1 zeigt den ganzen Empfänger; jede Stufe verengt die Ansicht um die Abstimmung um denselben Faktor, sodass der Zoom gleichmäßig wächst, bis auf wenige kHz bei ×20. Die Schaltfläche neben dem Regler geht mit jedem Klick eine Stufe weiter und nach ×20 zurück auf ×1.

**Verwenden, wenn**: Sie Signale deutlicher sehen oder genauer abstimmen möchten.

**To Band** zeigt das ganze Band der eingestellten Frequenz, mit 5 kHz Rand an jeder Seite. Der Zoom-Regler geht dabei mit auf die Ansicht des Bandes, sodass die nächste Bewegung des Reglers vom Band aus weiterzoomt statt vom ganzen Empfänger. Die Bandtasten bewegen den Regler genauso. **In** und **Out** verschieben ihn um einen Schritt, **Max** stellt ihn auf ×20 und **Min** auf ×1, sodass der Regler immer den aktuellen Zoom zeigt. Auch Zoomen mit dem Mausrad (oder mit zwei Fingern auf dem Telefon) bewegt ihn, auf den nächstliegenden Schritt.

### Auto Adj. (Wasserfall)

Der Schalter **Auto Adj.** unter den Wasserfall-Bedienelementen stellt Helligkeit und Kontrast des Wasserfalls selbst ein. Er misst das Grundrauschen über die sichtbare Spanne und macht daraus einen gleichmäßigen, dunklen Hintergrund – auch dort, wo das Rauschen in einem Teil der Spanne anders ist als im anderen – und spreizt alles darüber, sodass schwache Signale hervortreten und die stärksten die obersten Farben erreichen. Das funktioniert mit jeder Farbpalette gleich. Auch die Spektrumkurve über dem Wasserfall folgt ihm, wie die 3D-Ansicht; ihre Höhen sind dann die angepassten Pegel statt dB, deshalb ist ihre dB-Skala bei eingeschaltetem Auto Adj. ausgeblendet. Solange er eingeschaltet ist, sind die Regler Min und Max gesperrt und zeigen das gemessene Grundrauschen und die Spitze; beim Ausschalten kehren sie zu den Einstellungen des Bandes zurück. SERVICES, HF FAX und NAVTEX schalten Auto Adj. beim Start ein und beim Beenden oder bei der Wahl eines anderen Decoders wieder aus; dazwischen lässt sich der Schalter weiterhin von Hand bedienen.

### 3D-Spektrum

Die Schaltfläche **3D** neben **Reverse** unter den Wasserfall-Bedienelementen zeigt das Spektrum als Relief der letzten Sekunden: die Frequenz in der Breite, die Zeit in die Tiefe des Bildes, die Signalstärke als Höhe. Es verwendet dieselben Farben, dieselbe Helligkeit (Min), denselben Kontrast (Max) und dasselbe Auto Adj. wie der Wasserfall und folgt Zoom und Verschieben wie das flache Spektrum. Ein Klick stimmt ab, Ziehen verschiebt das Band und das Mausrad zoomt, genau wie im flachen Spektrum. Das Relief verjüngt sich nach hinten wie ein schräg betrachteter Tisch, und je weiter hinten eine Zeile liegt, desto niedriger sind ihre Spitzen. Ein Klick auf eine ältere Zeile stimmt auf deren Frequenz ab, und die Frequenzanzeige unter der Maus nennt dann auch das Alter der Zeile (zum Beispiel 7.074.000 · −6 s). Die Schaltfläche **⚙** öffnet zwei Schieberegler: **Angle** (wie steil der Boden nach hinten ansteigt) und **Depth** (wie stark sich das Relief nach hinten verjüngt und seine Zeilen niedriger werden); **Reset** stellt die Vorgaben wieder her, und Ihre Einstellung wird im Browser gespeichert. Die Marken links zeigen, wie viele Sekunden eine Zeile zurückliegt, die rechts, wie viele dB über dem Min-Pegel eine Spitze reicht (bei eingeschaltetem Auto Adj. sind sie ausgeblendet). **✕ 2D** oder ein erneuter Klick auf 3D kehrt zum flachen Spektrum zurück; die Wahl wird im Browser gespeichert. Die Ansicht braucht WebGL2, das jeder aktuelle Browser bietet; ohne WebGL2 erscheint die Schaltfläche nicht. Eine Videoaufnahme bei geöffneter 3D-Ansicht nimmt die 3D-Ansicht anstelle des flachen Spektrums auf. Die 3D-Ansicht ist von PhantomSDR-ORSAT von F1NSK übernommen.

**Cursorlinie.** Wo immer die Maus über dem Spektrum, dem Wasserfall oder der 3D-Ansicht steht, markiert eine gestrichelte gelbe Linie diese Frequenz im Spektrum und im Wasserfall, und das Spektrum zeigt sie in MHz an.

### Aktivitätsmarker

Der Empfänger selbst sucht in den Amateurfunkbändern nach SSB-Sprache, CW und Digitalsignalen, und die Seite markiert sie oben im Spektrum, 2D und 3D: **grün** für SSB, **gelb** für CW, **magenta** für digital. Jeder Balken überspannt sein Signal, trägt eine Beschriftung, wo Platz ist, und verblasst mit dem Alter. Eingeschaltet werden sie mit dem kleinen Schiebeschalter in der linken oberen Ecke des Spektrums; bis dahin bleiben sie aus, und Ihre Wahl merkt sich Ihr Browser. Wie die anderen Marker erscheinen sie bei einer Spanne von 3,5 MHz oder weniger. Ein Klick auf einen Marker stimmt darauf ab, mit der Skalenfrequenz und Betriebsart (USB, LSB oder CW), die der Empfänger ermittelt hat.

Die Marker stammen aus dem Wasserfallspektrum, das der Empfänger ohnehin berechnet: Es wird kein Audio dekodiert. Signale unter etwa 10 dB SNR (schwaches SSB ausgenommen), alles, was breiter als ein Kanal ist, und ein Dauerträger, der 10 Minuten lang nie abreißt, werden weggelassen. Breite Digitalarten wie RADE können als SSB erscheinen.

> **Für den Stationsbetreiber:** Die Marker sind standardmäßig für die Amateurfunkbänder im Empfangsbereich des Empfängers eingeschaltet (auf 2 m: 144,0–144,4 MHz). Um sie abzuschalten oder die Bänder zu wählen, fügen Sie der `config*.toml` des Empfängers einen Abschnitt `[activity]` hinzu — `enabled = false` oder `bands = ["7000000-7200000", "14000000-14350000"]` — und starten Sie den Empfänger neu. Eine noch nicht aktualisierte Station blendet den Schalter einfach aus. Sie lassen sich auch pro Empfänger im Admin-Panel schalten: **Receivers → ✎ CHANGE SETTINGS → ACTIVITY MARKERS**.

### Audioanalysator

Die Schaltfläche **📊 Show** im Bereich Spectrogram öffnet den Audioanalysator unter dem Wasserfall; **📊 Hide** schließt ihn. Er zeigt das Audio, das Sie hören, nach der Demodulation als Spektrum mit dB-Raster und gelber Spitzenwertlinie. **Gain** hebt oder senkt die Kurve, **Color** wählt ihre Farben. Das Spektrum wird als Relief gezeichnet, beleuchtet von rechts oben. In den Rainbow-Farben wird jeder Balken danach gefärbt, wie weit er bei seiner Frequenz über dem Rauschen steht — dunkelblau für das Rauschen, auch in Sprechpausen, wenn die AGC es anhebt, dann blau, cyan, gelb, orange und rot für immer stärkere Signale —, während seine Höhe weiterhin an der dB-Skala abzulesen ist. Wie das Hauptspektrum sind der Analysator und seine Berichte auf schwarzem Grund gezeichnet, mit grauen Rasterlinien.

- **Frequenzachse.** Sie folgt der Betriebsart: 0–4,5 kHz bei SSB, 0–2 kHz bei CW, 0–5,5 kHz bei AM und FM. Bei LSB ist sie umgekehrt (hohe Töne links), sodass sie in derselben Richtung wie das HF-Spektrum läuft. Eine cyanfarbene Linie markiert die eingestellte Frequenz (bei CW den 600-Hz-Ton), und unter der Maus zeigt der Analysator die Audiofrequenz und die HF-Frequenz in kHz.
- **Bandbreitenmarken.** Farbige Marken zeigen die empfohlenen Breiten der Betriebsart — SSB-Standard 300–2700 Hz und ESSB 50–4000 Hz, CW 500 Hz und 250 Hz, AM-Rundfunk und AM-Amateurfunk —, ein gestrichelter weißer Rahmen Ihr aktuelles Filter. Die Standardbreite erscheint als durchgezogene cyanfarbene Linie, die Alternative (ESSB, CW 250 Hz, AM-Amateurfunk) gestrichelt in Hellblau.
- **HF-Ansicht bei AM und FM.** Demoduliertes Audio hat keinen Träger, daher zeigt der Analysator die Station in diesen Betriebsarten so, wie sie im Wasserfall steht: Träger in der Mitte, Seitenbänder links und rechts. Ihre Skala zeigt dB über dem Rauschen.
- **Belegte Bandbreite.** Die Zeile unter dem Spektrum nennt die Breite, die die eingestellte Station belegt (−26-dB-Methode, im Wasserfall gemessen), mit einer Bewertung für SSB, AM und CW: grün innerhalb der Norm, gelb breit (eine ESSB-Station erscheint gelb), rot für wahrscheinlichen Splatter, der zusätzlich im Spektrum schattiert wird. Nötig sind etwa 2 s Messungen; statische Störungen (Knacke) werden ignoriert.
- **Kein Zoom nötig.** Solange der Analysator offen ist, hält die Seite eine zweite, unsichtbare Wasserfall-Verbindung, auf die Station zentriert und mit der feinen Auflösung, die die Messungen brauchen — so funktionieren die HF-Ansicht und alle HF-Messungen bei jedem Zoom des Wasserfalls. Sie wird mit dem Analysator geschlossen. Sie kostet etwa 12–14 KB/s (rund 45 MB pro Stunde) zusätzliche Daten, solange der Analysator offen ist; schließen Sie ihn bei einer Verbindung mit Datenvolumen, wenn Sie ihn nicht brauchen.
- **Abstimmen im Analysator.** Die eingestellte Frequenz in der Kopfzeile des Analysators stimmt wie die Hauptanzeige ab: Maus über eine Ziffer und scrollen, oder Linksklick für einen Schritt nach oben und Rechtsklick nach unten; ein Klick neben die Ziffern öffnet das Ziffernfeld. Ein Klick auf das Feld der Betriebsart öffnet ein Menü der Betriebsarten.
- **Mute.** Die Schaltfläche Mute in der Kopfzeile des Analysators schaltet den Empfänger stumm, während die Analyse weiterläuft — um die eigene Aussendung zu prüfen, ohne sie ins Mikrofon zurückzuspielen. Dort stummgeschalteter Ton kommt zurück, wenn der Analysator schließt.

**SSB-Audiobericht.** Bei USB und LSB öffnet sich unter dem Analysator ein Berichtsfeld. Über ein gleitendes Fenster von 20 s, und nur solange die Station spricht, bewertet es die Klangbalance — Tiefen (100–300 Hz) und Präsenz (1,5–2,7 kHz) gegenüber den Mitten, verglichen mit der gewählten Referenz: **Standard SSB**, **DX / punch** oder **ESSB / hi-fi** —, dann Kompression, Netzbrummen (Linien bei 50/100/150 oder 60/120/180 Hz), Trägerrest und Gegenseitenband (beide im Wasserfall gemessen) sowie die belegte Bandbreite. Jede Zeile erhält einen grünen, gelben oder roten Punkt; eine nicht messbare Zeile sagt, warum — meist wegen des Empfangsfilters (für die Tiefen muss seine untere Kante bei etwa 120 Hz oder darunter liegen). Oberhalb von 2,7 kHz wird nichts bewertet, der Analysator zeigt es aber weiterhin. Die mittlere Form der Stimme wird im Analysator als blaue Kurve gezeichnet. **Store A** behält sie als gestrichelte Kurve A, um nach einer Einstellungsänderung der Gegenstation zu vergleichen; **Clear A** entfernt sie, **↺ Restart** beginnt die 20 s von vorn. **Generate a listening report** lädt eine HTML-Datei für die Gegenstation herunter, mit den Bewertungen, einem Bild des Spektrums und den letzten 20 Sekunden Audio. Die Messungen sind Richtwerte: Fading sowie Filter und AGC des Empfängers beeinflussen sie, wählen Sie daher die langsame AGC (Slow). Analysator und Bericht sind übernommen von PhantomSDR-ORSAT von F1NSK.

**AM- und FM-Bericht.** Bei AM, C-QUAM und FM öffnet sich unter dem Analysator stattdessen ein Berichtsfeld für diese Betriebsarten. Hier sagt das Audio des Empfängers wenig über den Sender — der AM-Träger wird aus dem Audio entfernt, und die AGC bestimmt den Pegel —, daher bewertet der Bericht die Station über ein gleitendes Fenster von 20 s vor allem am HF-Spektrum. Bei **AM**: Modulationsgrad (Mittel und Spitze, aus der Leistung der Seitenbänder gegenüber dem Träger), Gleichgewicht der beiden Seitenbänder, Ablage des Trägers von der eingestellten Frequenz, Audiobandbreite, Netzbrummen und belegte Bandbreite. Bei **FM**: Hub (Näherung, aus der 99-%-Bandbreite nach der Carson-Regel), die 99-%-Bandbreite mit dem passenden Kanalraster (12,5 oder 25 kHz), Frequenzablage, Audiobandbreite, gegebenenfalls der CTCSS-Ton und Netzbrummen. Der Wasserfall mittelt jede Zeile über etwa 0,1 s, daher erscheint der Spitzenmodulationsgrad niedriger als auf einem Oszilloskop; ein Träger, der das obere Ende der Wasserfallskala erreicht, ist zu stark zum Messen, und der Bericht sagt das. Die Trägerablage enthält auch den Frequenzfehler des Empfängers selbst. **↺ Restart** und **Generate a listening report** funktionieren wie im SSB-Bericht.

### Transceiver-Steuerung (CAT)

Ihr eigener Transceiver und die Empfängerseite lassen sich auf derselben Frequenz halten: Drehen Sie am Abstimmknopf des Funkgeräts, folgt der Wasserfall – oder klicken Sie auf ein Signal im Wasserfall, und das Funkgerät stimmt darauf ab. Das betrifft nur *Ihre* eigene Hörsitzung; niemand sonst am Empfänger merkt etwas davon.

**Mit Desktop PhantomSDR+ (ab 4.0).** Die Desktop-Anwendung hat ein Menü **Rig**. *Rig → Rig control...* öffnet ein Fenster, in dem Sie Ihr Funkgerät und den Verbindungsweg wählen; das Menü selbst schaltet die Synchronisierung ein und aus. Synchronisiert werden Frequenz, Betriebsart und Filterbreite, in eine Richtung oder in beide, und auf Wunsch wird der Empfänger während des Sendens stummgeschaltet. Neben PhantomSDR-Plus steuert sie auf dieselbe Weise auch Empfänger **KiwiSDR, PA3FWM WebSDR und UberSDR**. Das Funkgerät wird auf einem von vier Wegen erreicht: Version 6.0 bringt Wasserfall und S-Meter des Funkgeräts am oberen Rand des Empfängerfensters (*Rig → Show rig waterfall and S-meter*) und eine Verbindung **Icom LAN / WiFi**, zum Beispiel für ein IC-705 über WLAN.

- **Integriert** – ohne weitere Software: Icom (CI-V), Yaesu (neues CAT sowie FT-817/857/897), Kenwood, Elecraft, FlexRadio SmartSDR CAT, QRP Labs und andere Kenwood-kompatible Geräte.
- **Hamlib** – jedes Funkgerät, das Hamlib kennt, mehr als 300, ausgewählt aus einer durchsuchbaren Liste. Die Windows-Installer enthalten Hamlib; unter Linux installieren Sie `libhamlib-utils`.
- **rigctld im Netzwerk** – ein bereits laufender `rigctld`.
- **flrig** – für ein Funkgerät, das flrig schon mit fldigi, WSJT-X oder einem Logbuch teilt.

Die Anwendung, ihre Installer und das vollständige Handbuch finden Sie unter [Desktop PhantomSDR+](https://phantomsdr.psychomed.gr/desktop.html).

**Auf der Empfängerseite selbst.** Die Schaltfläche **TCI-CAT** (**CAT** im kompakten Layout) öffnet das CAT-Fenster. **TCI** verbindet mit ExpertSDR, AetherSDR oder Thetis auf Ihrem Computer oder über die mitgelieferte Brücke mit jedem Hamlib-Funkgerät; **Direct USB** spricht direkt über das USB-Kabel mit dem Funkgerät, ohne weitere Software, in Chrome, Edge, Opera oder Firefox 151+ auf einer https://-Seite, und kann das Funkgerät auch ein- und ausschalten. **CAT Sync**, **Split** und **Mute on TX** stehen in einer Zeile: Split lässt das Funkgerät, wo es ist, während Sie auf der Seite abstimmen, und Mute on TX schaltet die Seite stumm, während Sie senden. Bei einem Icom, der sein Skop sendet (IC-7300 und andere), zeigt ein Schalter **Rig scope** dieses Skop als Wasserfallstreifen unter dem des Empfängers, auf denselben Frequenzen.

**Mit einem Webbrowser.** Das [CATsync Tool for WebSDRs](https://catsyncsdr.wordpress.com/) (Windows) koppelt ein Funkgerät an die im Browser geöffnete Empfängerseite. Es synchronisiert Frequenz und Betriebsart.

**Filterbreite und Stummschaltung beim Senden** funktionieren mit KiwiSDR-, WebSDR- und UberSDR-Empfängern sowie mit einem PhantomSDR-Plus-Empfänger mit 4.1.0 oder neuer. Bei einem älteren PhantomSDR-Plus werden Frequenz und Betriebsart weiterhin synchronisiert, der Filter nicht.

Das vollständige Handbuch — jede Einstellung, die unterstützten Geräte, wie verhindert wird, dass sich beide Seiten bekämpfen, und die Fehlerbehebung — ist **[Transceiver-Steuerung](RIG_CONTROL.md)**.

---

## Demodulationsarten

### AM (Amplitudenmodulation)

**Verwendet für:**
- Flugfunk
- AM-Rundfunk
- Teile des Amateurfunks
- Seefunk

### QUAM (C-QUAM-AM-Stereo)

**Verwendet für:**
- Mittelwellensender, die AM-Stereo ausstrahlen

**Eigenschaften:**
- 10 kHz breit, wird als Stereopaar statt als Mono-AM decodiert
- Die Tastenbeschriftung wird **grün**, wenn der Empfänger Stereo spielt: Der 25-Hz-Stereopilot der Station ist vorhanden und sauber. Bei einer gewöhnlichen AM-Station, in tiefem Fading oder wenn eine andere Station auf demselben Kanal ins Stereosignal einstreut, spielt er Mono und die Beschriftung wird nicht grün. Stereo setzt etwa zwei Sekunden nach dem Abstimmen ein
- Zwei Decoder laufen nebeneinander — ein vollständiger C-QUAM-Decoder für die beste Kanaltrennung bei ruhigem Träger und ein robusterer während des Fadings — und der Empfänger wechselt selbst zwischen ihnen. Der 25-Hz-Pilot wird aus dem Ton herausgefiltert
- Aus AM heraus schaltet ein weiterer Druck auf synchrone AM-Demodulation am Träger um; die Beschriftung wird **gelb** und zeigt `SAM`. Ein dritter Druck führt zurück zu einfachem AM
- Solange SAM läuft, erscheint unter den Statusanzeigen eine Zeile wie `SAM +3.2 Hz · 97%` (beim digitalen S-Meter unter VFO | Betriebsart | Bandbreite): wie weit der Träger des Senders von der Abstimmung entfernt ist (+ = darüber) und wie gut der Detektor eingerastet ist — gelb ab 85 %, unter 60 % wieder grau. Gelb heißt nur, dass ein stetiger Träger da ist, nicht welche Betriebsart: Auch ein gewöhnlicher AM-Träger auf einer als DRM markierten Frequenz färbt sie gelb Da der Empfänger jede Betriebsart genau auf die Skalenfrequenz abstimmt, zeigt ein Sender auf seiner Nennfrequenz nur wenige Zehntel Hertz; ein größerer Wert ist die Ablage des Senders selbst.
- C-QUAM-Audio wird mit Opus übertragen, alle anderen Betriebsarten nutzen FLAC

**Bewährte Vorgehensweise:**
- Nachts auf starken Mittelwellensignalen nach der grünen Beschriftung suchen
- Klingt Stereo instabil, ist `SAM` bei schwachem Träger die ruhigere Wahl

### FM (Frequenzmodulation)

**Verwendet für:**
- VHF-/UHF-Amateurfunkrelais
- Behördenfunk (Polizei, Feuerwehr, Rettungsdienst)
- kommerziellen Betriebsfunk
- einige Satellitenverbindungen

**Filterbreite.** Unter 30 MHz öffnet FM 10 kHz breit. Über 30 MHz (6 m, 4 m, 2 m, 70 cm und höher) öffnet es auf dem 12,5-kHz-Kanal, unter der Frequenz als **12.50 kHz** angezeigt. Ein Empfänger, der seinen Ton mit 12 kHz sendet, demoduliert davon 11,96 kHz, die größte Breite, die er annimmt; das fasst ein ganzes FM-Signal im 12,5-kHz-Raster. Eine Breite, die Sie durch Ziehen der Filterkanten einstellen, bleibt erhalten und wird so angezeigt, wie sie ist.

### USB (oberes Seitenband)

**Verwendet für:**
- KW-Amateurfunk (oberhalb 10 MHz)
- die meisten digitalen KW-Betriebsarten
- Seefunk (oberhalb 8 MHz)

### LSB (unteres Seitenband)

**Verwendet für:**
- KW-Amateurfunk (unterhalb 10 MHz)
- einige digitale KW-Betriebsarten
- Seefunk (unterhalb 8 MHz)

### CW (Continuous Wave / Morsetelegrafie)

**Verwendet für:**
- Amateurfunktelegrafie
- Navigationsbaken
- Zeitzeichensender

**Filter:** CW öffnet 250 Hz breit (±125 Hz um den Ton). Für engeres Hören hat das Fenster **IF Filters** die Tasten **100 Hz** und **250 Hz**, und die Kanten des Durchlassbereichs lassen sich noch enger ziehen; bei 100 Hz muss das Signal auf etwa ±50 Hz genau abgestimmt sein. Der CW-Decoder und die MORSE-Marken stellen, solange sie laufen, ihren eigenen ±250-Hz-Filter ein.

### CW-L (CW, unteres Seitenband)

Derselbe 250-Hz-Morsefilter wie **CW**, der Ton wird aber unterhalb statt oberhalb des Trägers entnommen. Nützlich, wenn ein Signal auf der unteren Seite besser aufzunehmen ist oder ein störender Träger direkt über dem gewünschten liegt.

**Auf der Desktop-Seite gibt es keine CW-L-Taste.** Deren Betriebsartenreihe lautet `USB · LSB · CW · AM · QUAM · FM · IQ`. CW-L wird auf der vereinfachten Seite `/mobile` angeboten; am Desktop lässt es sich weiterhin über einen Link oder ein Lesezeichen setzen, das es benennt.

Auch für KiwiSDR oder UberSDR geschriebene Links funktionieren: `modulation=CWU` (oder `CW-U`) öffnet in CW, `modulation=CWL` in CW-L.

### WBFM (Breitband-FM)

**Verwendet für:**
- UKW-Rundfunk (88-108 MHz)
- einige Satelliten-Downlinks

### IQ (rohes I/Q)

**Verwendet für:**
- einen Ausschnitt des Bandes aufzuzeichnen und später in HDSDR, SDR#, SDR++ oder SDRuno abzuspielen
- das Hören mit einem anderen Programm — auch ein KiwiSDR-Client kann es anfordern

**Eigenschaften:**
- 12 kHz des Bandes um die Abstimmung, als I und Q — als Stereo zu hören, I links und Q rechts, so wie ein KiwiSDR es abspielt. Es klingt wie Rauschen: Es ist das Signal vor jeder Demodulation
- verlustfrei übertragen (FLAC), nie mit Opus, das das I/Q zerstören würde
- der Pegel folgt dem Band: Rauschen bleibt leise (etwa −45 dBFS), ein starker Sender wird auf etwa −20 dBFS gebracht. NR, NB, NS, AN, AI und die Rauschsperre wirken nicht, und die Wahl von IQ schaltet einen laufenden Decoder ab
- **Audio** unter *Recording Options* zeichnet das I/Q auf; nach dem Stoppen speichert **Download IQ** es als WAV-Datei (16 Bit Stereo, 12 kHz), zum Beispiel `PhantomSDR_20261026_031500Z_6030000Hz_IQ.wav`. HDSDR, SDR# und SDRuno lesen Frequenz und Uhrzeit aus der Datei, SDR++ aus dem Namen, so dass die Aufnahme schon abgestimmt öffnet
- die Station entscheidet: Die Taste erscheint nur, wo `[server] iq` eingeschaltet ist (die Voreinstellung)

**Bewährte Praxis:**
- den gewünschten Sender in die Mitte legen — die Aufnahme umfasst ±6 kHz um die Abstimmung (±12 oder ±24 kHz bei breiterem IQ, siehe unten)
- um einen Sender zu hören, ist eine normale Betriebsart einfacher; IQ ist für Aufnahmen, für andere Software und um mehrere Sender zugleich zu hören (unten)

#### Breiteres IQ: 24 und 48 kHz

Wo die Station es anbietet, hat das Feld IQ Demodulators die Auswahl **Width: 12 kHz · 24 kHz · 48 kHz**. 24 kHz erfasst die breiten DRM-Modi oder einen Sender mit seinen beiden Nachbarn, 48 kHz eine ganze Gruppe von Rundfunksendern oder einen CW-/Digital-Bereich. Der Durchlassbereich im Wasserfall und das Bild im Feld folgen der Breite, eine Aufnahme wird in dieser Breite gemacht (eine WAV mit 24 oder 48 kHz), und Ihr Browser merkt sich die Wahl. Ein breiteres IQ kostet die Station mehr Upload — etwa 0,7 Mbit/s pro Hörer bei 24 kHz und 1,4 Mbit/s bei 48 kHz, gegenüber 0,35 bei 12 kHz —, deshalb legt die Station fest, wie viele Hörer es gleichzeitig nutzen dürfen; sind alle Plätze belegt, bleiben Sie bei 12 kHz (das Feld sagt es), und die Seite fragt alle 30 Sekunden erneut. Für Dream oder ein anderes Programm an einem virtuellen Kabel mit 48 kHz stellen Sie auch das Kabel auf 48 kHz. KiwiSDR-Clients bekommen immer 12 kHz.

#### IQ-Demodulatoren

Solange der Empfänger in IQ ist, öffnet sich unter den Decodern ein Feld **IQ Demodulators**. Es betreibt bis zu sechs Empfänger auf dem I/Q in Ihrem Browser — der Empfänger wird nicht umgestimmt, und der Rechner der Station hat keine zusätzliche Arbeit:

- Das Bild zeigt die ganze IQ-Breite (12, 24 oder 48 kHz) um die Abstimmung mit den echten Frequenzen; jeder Demodulator ist ein farbiges Band, seine eigene Abstimmung eine Linie darin. Ein Klick ins Bild setzt den ausgewählten Demodulator dorthin; das Mausrad darüber verschiebt ihn um 10 Hz (Umschalt 100 Hz)
- Jede Zeile hat die Betriebsart (USB, LSB, CW, AM, DSB, FM), die Frequenz mit den Tasten « ‹ › » (100 und 10 Hz), eine Pegelanzeige, **M** zum Stummschalten und **✕** zum Entfernen. Die ausgewählte Zeile hat zusätzlich **Width**, **Volume** und **Pan**
- **DSB** folgt dem Träger selbst (eine Trägerregelschleife): Auf wenige zehn Hz an den Träger gesetzt, bleibt der Ton sauber und stabil — bei DSB mit unterdrücktem Träger ebenso wie bei AM, wo sie als Synchron-AM arbeitet
- **+ Add** fügt einen Demodulator auf der Abstimmung hinzu, bis zu sechs. **Demodulators** / **Raw I/Q** wählt, ob Sie diese oder das reine I/Q hören
- Sie sind relativ zur Abstimmung gesetzt, das Abstimmen des Empfängers verschiebt also alle zusammen; ein Sender mehr als 6 kHz von der Abstimmung entfernt ist nicht im Datenstrom
- Beispiel: eine DX-Station im Split-Betrieb — ein LSB-Demodulator auf dem DX, nach links gelegt, und einer auf den Rufenden einige kHz höher, nach rechts
- Ihre Demodulatoren merkt sich Ihr Browser. Die Rauschfilter (NR, NB, NS, AN, AI) wirken in IQ nicht: verringern Sie stattdessen **Width**

---

## Digitale Decoder

PhantomSDR-Plus enthält integrierte Decoder für digitale Betriebsarten. Eine vollständige Anleitung finden Sie unter [Decoder](DECODERS.md).

Der schnellste Weg ist die Tastenreihe **Decoders** im Hauptpanel, direkt unter **Wheel Tuning Steps**: zehn Tasten — **FT8, FT4, FT2, JS8, CW, WSPR, FAX, SSTV, NAVTX, FLDIGI** —, die mit einem einzigen Druck ihren Decoder starten, den Hauptschalter Decoder auf ON stellen und das Fenster des Decoders in den sichtbaren Bereich holen. Die Taste bleibt blau, solange der Decoder läuft; ein erneuter Druck stoppt den Decoder und schließt sein Fenster. Das Dropdown-Menü **Decoder Options** funktioniert weiterhin genau wie bisher und bleibt mit den Tasten synchron.

**RADE-v2U**, **RADE-v1L** und **RADE-v1U** (RADE Digital Voice) haben eigene Tasten neben der Überschrift **Modes** sowie in den Popup-Fenstern **Modes** und **Bands** und arbeiten nach demselben Prinzip: drücken zum Starten, erneut drücken zum Stoppen. **RADE-v2U** startet RADE V2, immer in USB; **RADE-v1L** und **RADE-v1U** starten RADE v1.

---

## Tastenkürzel

Tastenkürzel für zügigeres Arbeiten.

---

### Frequenzsteuerung

Die **Pfeiltasten** stimmen von überall auf der Seite ab:

- **Pfeil hoch / runter**: ±10 Hz; mit **Shift** ±1 kHz, mit **Ctrl** (oder **Cmd**) ±100 kHz, mit **Shift + Ctrl** ±1 MHz
- **Pfeil links / rechts**: ±100 Hz; mit **Shift** ±10 kHz, mit **Ctrl** (oder **Cmd**) ±500 kHz, mit **Shift + Ctrl** ±10 MHz
- **Rechte Ctrl-Taste**: verwirft die Nachkommastellen und stimmt auf das volle kHz auf oder unter der aktuellen Frequenz ab

Im Chatfeld, und immer wenn ein Regler, eine Liste oder ein Textfeld den Tastaturfokus hat, wirken die Pfeiltasten auf dieses Element, statt abzustimmen.

**Maus auf der Frequenzanzeige**: Zeigen Sie auf eine Ziffer; Rad nach oben oder Linksklick erhöht sie, Rad nach unten oder Rechtsklick verringert sie, jeweils um den Stellenwert der Ziffer (neun Ziffern, 100 MHz bis 1 Hz). Zwischen den Ziffern schrittet das Rad mit der Abstimmschrittweite des Bandes (1 kHz, sofern der Bandplan nichts anderes vorgibt); **Shift** für 1 kHz, **Alt** für 10 kHz. Ein Klick an eine andere Stelle des schwarzen Frequenz-/S-Meter-Kastens öffnet den Ziffernblock (Methode 2 unter *Auf eine Frequenz abstimmen*).

**Mausrad über dem Wasserfall**: zoomt. Mit **Ctrl** (oder **Cmd**) bzw. **Shift** wird stattdessen abgestimmt, mit **Shift + Ctrl** auf volle kHz gerundet.

**Escape** schließt das offene Pop-up-Fenster — Modes, Bands, IF Filters, TCI-CAT, Equalizer, Compressor, Bookmarks, Users, Statistics und die anderen — genau wie sein ✕, auch wenn der Cursor in einem seiner Felder steht. Sind zwei offen, schließt sich zuerst das obere.

> Page-Up- / Page-Down-Kürzel gibt es nicht.

### Screenreader

Blinde und sehbehinderte Hörer können PhantomSDR-Plus mit einem Screenreader bedienen: NVDA, JAWS oder Sprachausgabe (Narrator) unter Windows, VoiceOver auf dem Mac und auf iPhone/iPad, TalkBack unter Android, Orca unter Linux, ChromeVox unter ChromeOS. Jede Schaltfläche, jeder Regler und jede Liste hat einen gesprochenen Namen, und Pop-up-Fenster, die über die Tastatur geöffnet werden, übernehmen den Fokus und geben ihn beim Schließen zurück. Für sehende Hörer ändert sich am Bildschirm nichts.

Jedes Pop-up-Fenster — Keyboard Shortcuts, Connected Users, User Statistics, System Resources, die CTCSS-Tonauswahl, EiBi, die HFDL-Karte, die Emoji-Auswahl und der Ziffernblock für die Frequenz — wird als Fenster mit seinem Namen vorgelesen. Über die Tastatur geöffnet, erhält es den Fokus; **Escape** schließt es, und der Fokus kehrt zu der Taste zurück, die es geöffnet hat. Tasten, die ein Feld öffnen (der Audio-Analysator, QRSS, FreeDV Reporter, die Emoji-Auswahl, Open Additional Info), sagen, ob es offen ist.

Diese Kürzel funktionieren überall auf der Seite, auch beim Tippen in einem Feld:

- **Alt + Shift + F**: Frequenz, Betriebsart und Bandbreite ansagen
- **Alt + Strg (Ctrl)**: das Zahlenfeld für die Frequenz öffnen (beide Tasten zusammen drücken und loslassen)
- **Alt + Shift + S**: Signalstärke (S-Stufen und dBm) und SNR ansagen
- **Alt + Shift + R**: Text der Decoder vorlesen, ein / aus (FT8, FT4, FT2, JS8, WSPR, CW, NAVTEX, das FLDIGI-Fenster, HFDL, DSC, HF Selcall und ALE)
- **Alt + Shift + C**: neue Chat-Nachrichten vorlesen, ein / aus
- **Alt + Shift + H**: diese Kürzel ansagen

Auf dem Mac ist Alt die **Wahltaste (Option)**. Die beiden Vorlese-Schalter bleiben aus, bis Sie sie einschalten, und der Browser merkt sie sich. Nach dem Abstimmen mit den Pfeiltasten oder einem Wechsel der Betriebsart mit **l**, **u**, **a**, **q** oder **f** werden die neue Frequenz und die Betriebsart angesagt, sobald die Tasten ruhen. Mit NVDA oder JAWS brauchen die Einzelbuchstaben für die Betriebsart den Fokusmodus (NVDA + Leertaste), denn im Lesemodus verwendet der Screenreader diese Buchstaben selbst; die Alt + Shift-Kürzel funktionieren in beiden Modi.

Auf dem Telefon verwenden Sie die Seite /mobile: Frequenz, Schritte, Betriebsarten und Reiter haben Namen und sagen, welcher gewählt ist, das S-Meter lässt sich vorlesen, die Tasten **+** und **−** sagen die neue Frequenz an, und neue Chat-Nachrichten werden vorgelesen, solange der Chat-Reiter offen ist.

---

## Lesezeichen

Speichern Sie Ihre Lieblingsfrequenzen für den schnellen Zugriff. Sie können die Lesezeichenliste auch exportieren, lokal speichern und anschließend in ein beliebiges anderes PhantomSDR importieren.

Wenn sich Lesezeichen und Marker überlappen:

🔵 Lesezeichen (dünner cyanfarbener Rahmen, gelbe Schrift) erscheinen oben <br /> 🟡 Gelbe Marker erscheinen darunter <br />
✅ Klicks auf Lesezeichen haben Vorrang <br />


### Ein Lesezeichen hinzufügen

1. Auf die gewünschte Frequenz abstimmen
2. Auf die Schaltfläche „Bookmarks" klicken
3. Auf „Add Bookmark" klicken
4. Eine Beschreibung eingeben
5. Auf „Save" klicken

┌──────────────┬────────────────┬────────┐ │ Bookmark name│Label (optional)│ [Add]  │ └──────────────┴────────────────┴────────┘

### Verwendung:

**Lesezeichen hinzufügen:**
- Name: „Local News Station"
- Label: „NEWS"
- Auf Add klicken

**Anzeige im Wasserfall:**
- hineinzoomen, bis die Marker erscheinen
- ein marineblauer Kasten mit „NEWS" in fettem Gelb erscheint

**Lesezeichen anklicken:**
- stimmt auf die Frequenz ab
- stellt die Demodulationsart ein
- funktioniert genau wie ein Klick auf einen Marker

### Lesezeichen verwalten
- **Bearbeiten**: auf das Stiftsymbol neben dem Lesezeichen klicken
- **Löschen**: auf das Papierkorbsymbol neben dem Lesezeichen klicken
- **Exportieren**: Lesezeichen als JSON-Datei herunterladen
- **Importieren**: Lesezeichen aus einer JSON-Datei hochladen

### Lesezeichen weitergeben

1. Auf „Export Bookmarks" klicken
2. Die JSON-Datei an andere weitergeben
3. Die Empfänger klicken auf „Import Bookmarks"
4. Sie wählen Ihre Datei aus
---

## Nutzung auf Mobilgeräten

PhantomSDR-Plus funktioniert hervorragend auf Mobilgeräten!

### Zwei mobile Ansichten

Es gibt zwei Wege, den Empfänger auf dem Telefon zu benutzen:

- **`http://ihr_server:PORT/mobile`** — die vereinfachte Seite. Kein Wasserfall, dadurch etwa halb so viel Datenverbrauch. Frequenzeingabe, Abstimmschritte, Betriebsarten, S-Meter, Bänder, Lesezeichen, Benutzerliste und Chat.
- **Die erweiterte Ansicht** — das Telefon-Layout der Hauptoberfläche, mit Wasserfall und dem vollen Umfang der Bedienelemente.

Gewechselt wird mit den Schaltflächen am unteren Rand von `/mobile` (**Mobile extended view**, **Full desktop view**) und mit **Simplified mobile** in der erweiterten Ansicht.

**Auf dem Telefon bleibt die Frequenz in der Mitte.** In der erweiterten Ansicht steht die eingestellte Frequenz immer in der Mitte des Wasserfalls: Ein Tippen, eingegebene Ziffern, eine Bandtaste oder ein Link verschieben die Ansicht beim gewählten Zoom so, dass die neue Frequenz in der Mitte liegt. Ein Wischen mit dem Finger über den Wasserfall dreht die Frequenz wie ein Abstimmknopf — das Band gleitet unter der festen Anzeige durch. Das Desktop-Layout bleibt unverändert.

**Ihre Frequenz kommt mit.** Ein Ansichtswechsel lässt Sie auf demselben Signal — Frequenz und Betriebsart reisen im Link mit, Sie landen also nicht mehr auf der Standardfrequenz des Empfängers. Auch die Adresszeile folgt Ihrer Abstimmung: Neuladen, ein Lesezeichen oder ein an jemanden verschickter Link führen genau auf diese Frequenz zurück.

**Die Betriebsart folgt auf beiden Seiten dem Bandplan.** Stimmen Sie in ein Segment ab, das als AM, LSB, USB oder CW eingetragen ist — durch Eingeben einer Frequenz, schrittweises Abstimmen oder eine Bandtaste — schaltet der Empfänger auf diese Betriebsart um, auf der vereinfachten Seite ebenso wie in der vollen Oberfläche. Eine von Hand gewählte Betriebsart bleibt bestehen, solange Sie sich innerhalb desselben Segments bewegen; außerhalb der definierten Bänder wird Ihre Betriebsart nicht angetastet. Während **RADE** (RADEL/RADEU) läuft, behält es den Empfänger, sodass das Abstimmen den Decoder nicht unterbricht.

Beim Wechsel zwischen den beiden Ansichten kommt Ihre aktuelle Betriebsart mit; kennt die Zielansicht sie nicht, entscheidet der Bandplan für diese Frequenz — eine Rundfunkfrequenz kommt in AM an, 40 m in LSB, ein CW-Segment in CW. `SAM` auf der vereinfachten Seite wird in der erweiterten Ansicht zu AM mit dem Synchrondemodulator und umgekehrt. `RADEL` und `RADEU` gibt es nur auf der vereinfachten Seite; wechseln Sie von dort weg, bleibt die Frequenz erhalten und der Bandplan wählt die Betriebsart.

Eine Frequenz außerhalb des Empfangsbereichs wird auf die nächste Bereichsgrenze gezogen, ein alter Link kann Sie also nie außerhalb des Bandes stranden lassen.

## Fehlerbehebung

### Kein Ton

**Mögliche Ursachen:**
1. Browser stummgeschaltet → Lautstärkeregelung des Browsers prüfen
2. System stummgeschaltet → Lautstärke des Rechners prüfen
3. Schwaches Signal → auf ein stärkeres Signal abstimmen (S7+)
4. Falsche Betriebsart → andere Demodulationsarten ausprobieren

**Lösungen:**
1. Auf ein starkes Signal klicken (orange/rot im Wasserfall)
2. Prüfen, ob der Browser nicht stummgeschaltet ist (Stummsymbol im Tab)
3. Eine andere Frequenz ausprobieren
4. Die Seite neu laden (F5)

### Verzerrter Ton

**Mögliche Ursachen:**
1. Übersteuertes Signal → Signal zu stark
2. Falsche Betriebsart → AM-Signal in SSB gehört usw.
3. Störungen → Nachbarsignale strahlen ein

**Lösungen:**
1. Lautstärke verringern
2. Eine andere Demodulationsart ausprobieren
3. Ein schmaleres Filter verwenden
4. Von störenden Signalen wegstimmen

### Ton bricht ab oder hinkt hinterher

**Mögliche Ursachen:**
1. Unregelmäßige Verbindung → Pakete kommen zu spät, und der Puffer läuft leer
2. Ausgelastetes Telefon oder ausgelasteter Computer → der Browser kommt nicht hinterher

**Lösungen:**
1. Erhöhen Sie den Puffer um eine Stufe (siehe *Audiopuffer und Verzögerung*)
2. Ziehen Sie WLAN oder Kabel mobilen Daten vor
3. Schließen Sie andere Tabs und Apps

Für einen genaueren Blick öffnen Sie die Seite mit angehängtem `?diag=1` (zum Beispiel `http://your_server:PORT/mobile?diag=1`). Die Seite /mobile zeigt dann unter ihren Bedienelementen die Verzögerung, wie unregelmäßig die Verbindung ist und wie es um den Puffer steht; die Desktop-Seite schreibt dieselbe Zeile alle zehn Sekunden in die Browserkonsole (F12). Nützlich, wenn Sie dem Betreiber der Station ein Problem melden.

### Wasserfall wird nicht aktualisiert

**Mögliche Ursachen:**
1. Netzwerkproblem → langsame oder unterbrochene Verbindung
2. Browserleistung → zu viele geöffnete Tabs
3. Serverüberlastung → zu viele Nutzer

**Lösungen:**
1. Internetverbindung prüfen
2. Nicht benötigte Browser-Tabs schließen
3. Seite neu laden (F5)
4. Später erneut versuchen, wenn weniger Nutzer online sind

### Abstimmen auf eine Frequenz nicht möglich

**Mögliche Ursachen:**
1. Frequenz außerhalb des Bereichs → das SDR deckt diese Frequenz nicht ab
2. Falsches Eingabeformat → richtiges Format verwenden (z. B. „14200" statt „14.200.000")

**Lösungen:**
1. Frequenzabdeckung des SDR prüfen (auf der Seite angegeben)
2. Die angegebenen Formatbeispiele verwenden
3. Stattdessen in den Wasserfall klicken

---

**Viel Freude beim Erkunden des Funkspektrums mit PhantomSDR-Plus!**

**73 (beste Grüße) de SV1BTL, 9A7AOF, F1NSK & SV2AMK**

Installationsanweisungen finden Sie in [INSTALLATION.md](INSTALLATION.md). Technische Einzelheiten finden Sie in [PROJECT_STRUCTURE.md](PROJECT_STRUCTURE.md).
