# HamLab · pico-zephyr-winkeyer

[English](README.md) · [Firmware-Downloads](https://github.com/ukagit/pico-zephyr-winkeyer/releases) · [Apache-2.0](LICENSE)

**Ein CW-Keyer für den Raspberry Pi Pico, der sich mit dem Paddle bedienen lässt, auch mitten in einer Aussendung vom PC.**

DL2DBG · Firmware 1.0.0 · RP2040 · Zephyr · natives USB · ohne WLAN

[1 · Kennenlernen und bedienen](#bedienung) · [2 · Installieren und bauen](#installation) · [3 · Konzept und Praxistests](#konzept)

<a name="bedienung"></a>

## 1 · Vom ersten Punkt bis zum QSO

QLog sendet ein langes CQ. Eine Station antwortet früher als erwartet. Ein Druck aufs Paddle unterbricht die automatische Ausgabe. Jetzt gebe ich von Hand. Danach kann ich wieder Text vom PC senden, ohne den Keyer neu zu verbinden.

Genau diesen Wechsel haben wir mit dem Pico und einer angepassten QLog-Version am USB-Protokoll verfolgt. [Was dabei schiefging und wie wir es gelöst haben](#breakin), war eine der interessantesten Aufgaben des Projekts.

### Was kann der Pico?

- **Am Paddle arbeiten** mit Iambic A und B, einstellbarer Gewichtung und Strichlänge. Eine Stromversorgung genügt für den Betrieb ohne PC.
- **Mit dem PC morsen** über ein WinKey-kompatibles USB-Interface. Text, Tempo, Zeichen-Echo, Status, Pause, Puffer löschen und Tune sind implementiert.
- **DTR und RTS umsetzen** für Programme, die jedes Morsezeichen selbst takten. KEY und PTT stehen getrennt zur Verfügung.
- **Ohne Sendebetrieb üben** mit gesperrtem KEY-Ausgang, lokalem Mithörton und Anzeige der gegebenen Zeichen.
- **Mit einem Taster auskommen.** Kurzer Druck für das Tempo, langer Druck für Kommandos mit dem Paddle.
- **Den eigenen Ton wählen.** Passiver Piezo oder Sinus mit weichen Flanken, auch beide zusammen. Die Pegel sind getrennt regelbar.
- **Im laufenden Betrieb nachsehen.** Ein zweiter USB-Port zeigt Protokollverkehr, Zeitabweichungen und Gerätestatus, auf Wunsch als JSON.

### Vier Ausbaustufen, eine UF2-Datei

**Du kannst mit dem nackten Pico anfangen.** Stecke das USB-Kabel ein, spiele die [UF2-Datei per BOOTSEL auf](#installation) und gib den ersten Text am PC ein. Später kommen je nach Arbeitsplatz ein Paddle, der Mithörton und die Anzeige dazu. Für alle vier Stufen läuft dieselbe Firmware. Die Erweiterungen lassen sich auch einzeln kombinieren.

| Stufe | Hardware | Was sich damit machen lässt |
|---|---|---|
| **1 · USB-Keyer** | Raspberry Pi Pico (RP2040) und USB-Datenkabel | Über WinKey oder die Shell Text senden und WPM einstellen. Die eingebaute LED zeigt die Tastung. Ein angeschlossener Transceiver ist zum Ausprobieren überflüssig. |
| **2 · Buzzer und CMD** | Passiver Piezo an GP12 und Taster an GP2 gegen GND. Für Handbetrieb ein Paddle an GP14 und GP13 | Den Text hören, mit dem Paddle geben, per kurzem Tastendruck das Tempo ändern und mit langem Druck Morsekommandos aufrufen. Die hörbare Bestätigung erlaubt die Bedienung ohne Display. |
| **3 · OLED** | I²C-Display 128 × 64 mit SDA an **GP4** und SCL an **GP5** | Tempo, TX-Freigabe, Bedienmenü und selbst gegebene Zeichen ablesen. |
| **4 · Sinusausgang** | GP10 mit externem zweistufigem RC-Tiefpass | Weichen Mithörton mit einstellbaren Flanken an einen geeigneten hochohmigen Audioeingang führen. Mit `cw output sine` oder `cw output both` auswählen. |

**Zum Funkgerät** · Unabhängig von der Ausbaustufe benötigt der Tasteingang eine passende Ausgangsstufe an GP15. Im Referenzaufbau übernehmen PC817 die Trennung für KEY und optional für PTT an GP16. Für die reine USB-Erprobung bleiben diese Pins offen. TX startet immer gesperrt.

**Erste Minute mit Stufe 1** · Auf dem [Diagnoseport](#usbports) nacheinander eingeben. Die LED gibt TEST mit 18 WPM aus. Die vier Befehle erfordern weder Display noch Taster.

```text
cw help
cw status
cw speed 18
cw send "TEST"
```

**Ohne OLED arbeiten** · Bei aktivierter Anzeige prüft die Firmware beim Start einmal 0x3C und bei Bedarf 0x3D. Antwortet kein Display, erscheint in `cw status` der Zustand `OLED mode=ABSENT`. Ein negativer Wert bei `err` ist der letzte I²C-Rückgabewert. Die CW-Ausgabe läuft weiter. Es gibt keine periodischen Suchversuche.

| Shellbefehl | Wirkung |
|---|---|
| `cw oled off` | Ein erkanntes Display dunkel schalten und die Display-Zugriffe beenden |
| `cw oled on` | Anzeige freigeben und bei Bedarf neu suchen |
| `cw oled 60` | Ruhezeit auf 60 Sekunden setzen |
| `cw oled 0` | Nur die automatische Ruhezeit abschalten |
| `cw cmd s` | Auch die OLED-Freigabe und den Audio-Hauptschalter zusammen mit den übrigen Einstellungen speichern |

Wer dauerhaft ohne Display arbeitet, gibt einmal `cw oled off` und dann `cw cmd s` ein. Nach erfolgreichem Speichern entfällt ab dem nächsten Start auch die erste Displayabfrage. Die Ruhezeit selbst wird nicht gespeichert. Für den späteren Ausbau das ausgeschaltete Gerät verdrahten, einschalten, `cw oled on` eingeben, mit `cw status` die Adresse prüfen und mit `cw cmd s` speichern.

### Die ersten 60 Sekunden mit Paddle und OLED

Nach dem Einschalten läuft bei unbetätigtem Taster und freien Paddles die Begrüßung **HAMLAB WINKEYER  1.0.0  73 DE DL2DBG** durch. Die erste Bedienung beendet sie. Der Pico startet mit **TX OFF**. Für den ersten Versuch bleibt das Funkgerät abgesteckt.

1. Gib mit dem Paddle ein paar Zeichen. Die LED folgt der Taste, unten auf dem OLED erscheint der lokal erkannte Text.
2. Tippe den Taster kurz an und lass ihn los. Die WPM-Anzeige wird groß. DIT macht langsamer, DAH schneller. Für jeden Schritt das Paddle kurz loslassen.
3. Tippe erneut, um zum Betrieb zurückzukehren. Das neue Tempo gilt sofort.
4. Halte den Taster etwa 0,6 Sekunden, bis **CMD** erscheint. Lass ihn los, gib ein **M** (`--`) und warte die Zeichenpause ab. Der Pico zeigt und morst den aktuellen Iambic-Modus.
5. Zum dauerhaften Speichern erneut CMD öffnen und **S** (`...`) geben. Auf **SAVE OK** achten.

> **TX freigeben** · Im CMD-Modus **I** (`..`) geben. Derselbe Befehl sperrt TX wieder. Vor jeder Umschaltung die Anzeige prüfen. Ein gespeicherter Parametersatz enthält keine Sendefreigabe.

### Das OLED lesen

Oben stehen WPM, TX-Freigabe und Schnittstelle. **WK** zeigt eine offene WinKey-Sitzung, **DT** oder **RT** die verwendete KEY-Leitung der Bridge. Unten steht der CW-Text in großen Zeichen. Der Decoder wertet das eigene Paddle aus. Er empfängt kein Funk-Audiosignal.

| Rechteck oben rechts | Bedeutung |
|---|---|
| Leer | Taste offen |
| Halb gefüllt | Taste gedrückt, TX gesperrt. Ideal zum Üben |
| Ganz gefüllt | Taste gedrückt, TX freigegeben |

Die Anzeige zeigt die Tastlogik. Ob der Transceiver tatsächlich HF liefert, lässt sich daran nicht ablesen. Nach 60 Sekunden Ruhe wird das OLED standardmäßig dunkel. Die nächste Bedienung weckt es wieder.

### Kommandos am Paddle

CMD bei ruhender PC-Ausgabe öffnen, ein Zeichen geben und beide Paddles loslassen. Die meisten Befehle führen direkt zum Betrieb zurück. Die Bestätigung bleibt lokal. Während CMD verwirft der Pico eingehenden WinKey-Text. Nach zehn Sekunden ohne Eingabe verlässt er das Menü.

| Befehl | Morsecode | Wirkung |
|---|---|---|
| **I** | `..` | TX ein oder aus |
| **T** | `-` | Lokales Tune bei TX ON. DAH startet, DIT stoppt, Taster beendet. Automatisches Ende nach 5 s Dauerton |
| **O** | `---` | Audio-Hauptschalter einschließlich CMD-Ton und GP10-Träger |
| **V** | `...-` | Lautstärke in 30 Stufen plus Stille |
| **X** | `-..-` | CMD verlassen |
| W | `.--` | Tempo 10–50 WPM, auch per kurzem Tastendruck |
| A / B | `.-` / `-...` | Iambic A oder B wählen |
| M | `--` | Aktuellen Modus abfragen |
| F | `..-.` | Tonhöhe 200–1500 Hz in 10-Hz-Schritten |
| L | `.-..` | Gewichtung 10–90 % |
| R | `.-.` | Strichlänge 1,3–6,0 Punktlängen in Schritten von 0,1 |
| H | `....` | Gewichtung auf 50 % und Strichlänge auf 3,0 zurücksetzen |
| D | `-..` | Unbekannte Zeichen als Punkt-Strich-Folge anzeigen oder ausblenden |
| C | `-.-.` | Angezeigten Text löschen |
| S | `...` | Aktuelle Einstellungen im Flash sichern |
| / | `-..-.` | Werteübersicht anzeigen |
| ? | `..--..` | Abfrage öffnen, dann M, F, V, L, R, W, O, D oder I geben |

Bei W, F, V, L und R senkt DIT den Wert und DAH erhöht ihn. Der Taster schließt die Einstellung. Bei beiden aktiven Tonwegen verändert V beide Pegel gemeinsam. Getrennte Werte stellt man über die Shell ein.

**Beispiel für eine Abfrage** · CMD öffnen, `..--..` geben, **QUERY** abwarten, dann `.--` geben. Der Pico zeigt und morst das Tempo. Mit **?** gefolgt von **I** lässt sich die TX-Freigabe prüfen, ohne sie umzuschalten.

<a name="usbports"></a>

### Die zwei USB-Ports

Ein USB-Datenkabel genügt. Die Firmware stellt zwei serielle CDC-ACM-Schnittstellen bereit. Linux vergibt die Nummern dynamisch. Die Namen in der letzten Spalte sind Beispiele für lokal eingerichtete udev-Links.

| Funktion | Typisches Gerät | Beispiel mit udev |
|---|---|---|
| WinKey oder DTR/RTS | `/dev/ttyACM0` | `/dev/hamlab-keyer` |
| Zephyr-Shell und Diagnose | `/dev/ttyACM1` | `/dev/hamlab-debug` |

**Feste Gerätenamen unter Linux** · Die [udev-Regel](tools/99-hamlab-winkeyer.rules) einmal im Projektverzeichnis installieren. Sie verwendet Produktname und Interface und lässt die Zugriffsrechte unverändert.

```bash
sudo install -m 0644 tools/99-hamlab-winkeyer.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

Den Pico im Leerlauf abziehen und wieder verbinden. Mit `ls -l /dev/hamlab-*` prüfen. Bei einem Pico funktionieren die beiden kurzen Namen aus der Tabelle. Bei mehreren Picos können die kurzen Namen auf unterschiedliche Geräte zeigen. Dann ausschließlich `/dev/hamlab-keyer-<Seriennummer>` und `/dev/hamlab-debug-<Seriennummer>` mit derselben Seriennummer verwenden. Vorhandene lokale Regeln für andere HamLab-Geräte beibehalten.

Unter Linux helfen `ls -l /dev/serial/by-id/` und `ls -l /dev/ttyACM*` bei der Zuordnung. Öffne den Diagnoseport, drücke Enter und achte auf den Prompt `uart:~$`. Ersetze den Port im Beispiel bei Bedarf.

```bash
picocom -b 115200 /dev/ttyACM1
```

### Die Kommandozeile – der kurze Weg zu allen Einstellungen

Nach dem Öffnen von picocom arbeitest du direkt auf dem Pico. Das Funkprogramm kann währenddessen am anderen USB-Port verbunden bleiben. Gib am Prompt `uart:~$` nur den Befehl ein und bestätige mit Enter. Der Prompt selbst gehört nicht zur Eingabe.

```text
cw help
```

**Das ist der wichtigste Befehl für den Einstieg.** Er zeigt die in der laufenden Firmware verfügbaren CW-Befehle und Wertebereiche. `cw` ist der gemeinsame Befehlsname. In Version 1.0.0 erwartet er mindestens ein Unterkommando. Wer nur `cw` eingibt, kann deshalb eine Meldung zur Parameterzahl erhalten. Auch `cw cmd` ohne weiteren Buchstaben zeigt die Übersicht.

| Eingabe | Was passiert? |
|---|---|
| `cw status` | Aktuelle Werte lesen, ohne das schlafende OLED zu wecken |
| `cw speed 25` | Das Tempo sofort auf 25 WPM setzen |
| `cw cmd w` | Die WPM-Einstellung am OLED öffnen. Jetzt mit DIT und DAH ändern |
| `cw cmd x` | Den Einstellmodus verlassen |
| `cw cmd s` | Aktuelle Einstellungen speichern. Auf **SAVE OK** achten |

Mit `cw cmd` und einem Buchstaben erreichst du denselben Befehl wie über Taster und Paddle. Die Rückmeldung kommt je nach Befehl am OLED und als Mithörton. **Vorsicht bei `cw cmd i`** – jede Ausführung schaltet die TX-Freigabe um. Zum Nachsehen genügt `cw status`. Mit **Strg+A**, dann **Strg+X** verlässt du picocom.

**Erster Sendetest mit TX OFF** · Gib jede Zeile einzeln ein. Die Anführungszeichen halten den Text mit Leerzeichen zusammen.

```text
cw status
cw speed 18
cw tone 700
cw send "CQ CQ DE DL2DBG"
```

| Aufgabe | Shellbefehle |
|---|---|
| Hilfe und Zustand | `cw help`, `cw status`, `cw status json` |
| Betriebsart und Tempo | `cw mode a`, `cw mode b`, `cw speed 5` bis `cw speed 60` |
| Paddle-Befehle ausführen | `cw cmd m`, `cw cmd i`, `cw cmd s` |
| Ausgabe anhalten / OLED-Text löschen | `cw stop` / `cw clear` |
| OLED-Ruhezeit | `cw oled 60` in Sekunden, `cw oled 0` lässt das Display an |
| Tonweg wählen | `cw output buzzer`, `cw output sine`, `cw output both`, `cw output off` |
| Pegel in Prozent | `cw volume 80` für GP12, `cw sinevol 60` für GP10 |
| Sinus prüfen | `cw sine on`, `cw edge 5`, `cw sinetest`, `cw sine off` |
| USB-Verkehr beobachten | `cw debug on`, `cw debug status`, `cw debug off` |

`cw stop` bricht die Ausgabe ab. Im Bridge-Betrieb sperrt es zusätzlich TX. Im WinKey-Betrieb die Freigabe am OLED prüfen und bei Bedarf mit I ausschalten. Bei automatischer Auswertung von `cw status json` nur die JSON-Zeile übernehmen. Prompt und Befehlsecho gehören zur Shell.

### Eigene CW-Texte aus Linux und Python senden

Mit [tools/wkcw.py](tools/wkcw.py) kannst du den Pico direkt aus der Linux-Shell ansprechen. Python 3 genügt. Teste zuerst mit **TX OFF** im WinKey-Modus und schließe andere Programme, die den WinKey-Port belegen.

```bash
python3 tools/wkcw.py -w 18 "TEST DE DL2DBG"
date -u +"UTC %H %M" | python3 tools/wkcw.py
```

[Anleitung mit Installation, Pipes und Python-Beispielen](tools/README.md) · [Python-Beispiel](tools/wkcw_example.py)

### Mit `cw debug` dem WinKey-Verkehr zusehen

Kommt ein Zeichen vom PC an? Antwortet der Pico? Wer wartet gerade auf wen? Dazu kannst du den Datenverkehr am Diagnoseport mitlesen, ohne den WinKey-Port für das Funkprogramm zu schließen.

1. Zum Test TX OFF prüfen und den Keyer im WinKey-Modus lassen.
2. Auf dem Diagnoseport `cw debug on` eingeben.
3. Im **WinKey-Programm am PC** ein T senden. `cw send "T"` erzeugt das Zeichen lokal und durchläuft diesen USB-Empfangsweg nicht.
4. Mit `cw debug status` die Zähler abfragen und danach mit `cw debug off` die laufende Ausgabe beenden.

So sah ein einzelnes T bei 20 WPM und eingeschaltetem Zeichen-Echo im QLog-Test aus. Die Zwischenzeilen für weitere Zeichen sind ausgelassen.

```text
56613 RX 54 T TEXT [84]
56613 TX C4 . BUSY [196]
56974 TX 54 T CHAR ECHO [84]
```

Die erste Zahl ist die Zeit seit dem Start in Millisekunden. **RX** bedeutet vom PC zum Pico, **TX** vom Pico zum PC. Danach kommen das Byte in Hex, das druckbare Zeichen oder ein Punkt, die Bedeutung und der Dezimalwert in Klammern. Hier nimmt der Pico das T an, meldet sich beschäftigt und bestätigt das Zeichen 361 ms später. Wenn der Puffer leer ist, folgt normalerweise `C0 READY`.

**TX im Protokoll bedeutet eine USB-Antwort.** Auch bei gesperrtem Sender erscheinen TX-Zeilen. Die Freigabe für GP15 steht separat unter `CMD TX` in `cw status`. Ohne Datenverkehr bleibt die Debug-Ausgabe ruhig. Steigt `trace lost`, fehlen Einträge im Mitschnitt. Daraus allein folgt kein Verlust von Morsezeichen.

### Den PWM-Träger am Empfänger abschalten

Du hörst in den Zeichenpausen keinen Ton, siehst aber am Oszilloskop auf GP10 ein Rechteck? Solange der Sinusweg ausgewählt und der Audio-Hauptschalter an ist, hält die PWM den Ruhewert mit etwa 50 % Tastgrad. Der Träger liegt im Standard-Build bei **125 kHz**. Die Angabe `DMA=128 words/block` im Status bezeichnet die Blockgröße. Die eingestellten 700 Hz sind der hörbare Ton hinter dem Tiefpass.

| Ziel | Befehl | Wirkung an den Pins |
|---|---|---|
| Beide Tonwege abschalten | `cw output off` | GP12 geht auf LOW. GP10 geht nach dem Ausklingen auf LOW, der PWM-Träger verschwindet |
| Nur den Sinusweg entfernen | `cw sine off` | GP10 wird ruhig. Ein bereits gewählter Piezo bleibt aktiv |
| Gezielt nur den Piezo nutzen | `cw output buzzer` | GP12 taktet beim Geben mit der Tonfrequenz. Kein Träger an GP10 |
| Nur Sinus oder beide Wege wählen | `cw output sine` oder `cw output both` | Bei Audio master=ON führt GP10 wieder den PWM-Träger |
| Audio-Hauptschalter umlegen | `cw cmd o` | OFF setzt GP12 und nach dem Ausklingen GP10 auf LOW. Erneutes O gibt den zuvor gewählten Tonweg frei |

**Ruhe auf beiden Audioleitungen** · Bei `Audio master=OFF` bleiben auch Menüquittungen stumm. Weder WinKey-Startparameter noch ein neuer Tonweg heben diese lokale Sperre auf. Auch `cw sinetest` ist gesperrt. Mit `cw cmd o` wieder einschalten. Falls der gewählte Tonweg selbst `off` ist, zusätzlich z. B. `cw output buzzer` wählen. Der JSON-Status trennt `audio_master` von der Tonwegauswahl `output` und dem normalen Stummwert `muted`. Der Hauptschalter unterdrückt die PWM-Flanken an den Audioausgängen. Die interne Zeitbasis des Pico läuft weiter.

**Versuch am eigenen Empfänger** · Bei gleichem Empfangssignal und unveränderter Lautstärke zuerst `cw output both`, dann `cw sine off` eingeben. Nach dem Ausklingen mit `cw status` prüfen, ob `GP10 carrier OFF` erscheint. Mit `cw sine on` den Sinusweg zum Vergleich wieder zuschalten. So lässt sich prüfen, ob eine Störung mit dem PWM-Träger zusammenhängt.

**Audio aus ist keine TX-Sperre.** Auch mit `cw output off` kann der Pico bei TX ON den Transceiver tasten. Wer die gewählte Audioausgabe dauerhaft übernehmen möchte, speichert mit `cw cmd s`. Dabei werden auch die übrigen speicherbaren Einstellungen übernommen.

### Welchen Modus wähle ich am PC?

**Das Programm übergibt Text an den Keyer** · WinKey ist nach dem Start ausgewählt. Im Programm den WinKey-Treiber und den WinKey-Port wählen. Der Pico erzeugt das Timing. Für flwkey 1.2.4 die Option **Pot** einschalten, wenn Tempoänderungen vom Paddle am PC erscheinen sollen. Min WPM 10 und Rng WPM 40 decken den lokalen Bereich ab. Ein mechanisches Poti ist dafür nicht nötig.

**Das Programm schaltet DTR und RTS selbst** · Das WinKey-Programm schließen. Im Leerlauf auf dem Diagnoseport eingeben.

```text
cw interface dtr
cw ptt rts
cw status
```

Jetzt folgt KEY an GP15 der DTR-Leitung und PTT an GP16 der RTS-Leitung. Das PC-Programm bestimmt die Zeiten einschließlich Vor- und Nachlauf. Hardware-Flusssteuerung deaktivieren. Für reinen CW-Break-in am Funkgerät genügt `cw ptt off`. Umgekehrt geht auch `cw interface rts` gefolgt von `cw ptt dtr`.

Jede Interfacewahl setzt die PTT-Zuordnung zurück. Jede Änderung der Belegung sperrt TX. Den Port mit TX OFF öffnen, da Programme beim Öffnen beide Leitungen setzen können. Erst bei inaktiven Leitungen TX mit I freigeben. Nach mindestens 100 ms Ruhe `valid=1`, `armed=1` und `TX=1` prüfen. Mit `cw interface winkey` zurückwechseln und das WinKey-Programm neu verbinden.

**GP16 ist in dieser Version für die Bridge vorgesehen.** Paddle und WinKey erzeugen keine automatische PTT. Die Bridge fügt keine programmierten Verzögerungen hinzu. USB und die Abfrage im Pico können die Flanken zeitlich verschieben.

<a name="installation"></a>

## 2 · Installieren und selbst bauen

### Fertige Firmware per UF2 installieren

Für den **klassischen Raspberry Pi Pico mit RP2040 und 2 MiB Flash**. Diese Anleitung setzt eine für dieses Projekt gebaute UF2-Datei voraus. Wer nur den Quellcode hat, findet den Build direkt darunter.

1. Funkgerät abstecken und den Pico vom USB-Kabel trennen.
2. **BOOTSEL** gedrückt halten, das USB-Datenkabel einstecken und BOOTSEL loslassen.
3. Das Laufwerk **RPI-RP2** öffnen.
4. Die UF2-Datei auf das Laufwerk kopieren. Der Pico startet danach selbstständig neu.
5. Taster und Paddle beim Start loslassen. Begrüßung und **TX OFF** prüfen. Über die Shell zeigt `cw status` die Firmwareversion.

Für diesen Weg sind weder Zephyr noch Python erforderlich. Eine Datei mit der Endung `.patch` ist eine Quellcodeänderung und lässt sich nicht auf den Pico flashen.

### Schaltplan und Hardwareaufbau von DL2DBG

Die beiden Originalzeichnungen zeigen den Ausbau mit Paddle, CMD, Piezo, OLED, Sinus und einem KEY-Ausgang. Die optionale zweite Optokopplerstufe für PTT an GP16 ist in den Bildern nicht eingezeichnet.

> **Vor dem Nachbau beachten** · In der Skizze fehlt der LED-Vorwiderstand des PC817. Für die reale Schaltung einen zur LED und zum GPIO passenden Serienwiderstand vorsehen. Pinbelegung und Polarität des verwendeten Optokopplers prüfen. Die Darstellungen sind Aufbauhilfen. Die GPIO-Tabelle darunter legt die Signalzuordnung für diese Firmware fest.

**Schaltplan** · [Original öffnen](docs/keyer_schaltplan.webp)

![Schaltplan des Pico-Keyers mit OLED, DIT und DAH, Piezo, RC-Tiefpass und KEY-Optokoppler](docs/keyer_schaltplan.webp)

**Verdrahtung** · [Original öffnen](docs/keyer_shematic.webp)

![Pico mit OLED oben links, Taster, Piezo und Buchsen für Sinus, Paddle und KEY](docs/keyer_shematic.webp)

### Anschlüsse des Referenzaufbaus

| GPIO | Physischer Pico-Pin | Aufgabe |
|---|---:|---|
| GP4 / GP5 | 6 / 7 | I²C0 SDA / SCL zum 128 × 64 OLED, im Aufbau Adresse 0x3C |
| GP2 | 4 | CMD-Taster gegen GND, interner Pull-up |
| GP10 | 14 | Sinus als PWM für externen Tiefpass |
| GP12 | 16 | Passiver hochohmiger Piezo, im Aufbau mit 1 kΩ in Reihe |
| GP13 / GP14 | 17 / 19 | DAH / DIT gegen GND, interne Pull-ups |
| GND | z. B. 18 | Bezugspotential der Pico-Seite |
| GP15 | 20 | KEY, aktiv HIGH, über PC817 zum Tasteingang |
| GP16 | 21 | PTT, aktiv HIGH, über eigenen PC817 zum PTT-Eingang |
| GP24 | intern | VBUS-Erkennung des klassischen Pico |

> **Anschluss an den Transceiver** · Die GPIOs liefern 3,3-V-Logik. Im DL2DBG-Aufbau trennt je ein PC817 KEY und PTT galvanisch. Vorwiderstände und Ausgangsschaltung passend zum jeweiligen Eingang auslegen. Spannung, Strom und Polarität am Funkgerät prüfen. Die Tabelle ist eine Pinbelegung, kein vollständiger Schaltplan. Für hochohmige aktiv-HIGH-Treiber sind externe Pulldowns von z. B. 10 kΩ an GP15 und GP16 sinnvoll. Vor dem Start der Firmware bestimmt die Beschaltung den Ruhezustand.

### Neue Firmware aus dem Quellcode bauen

Vorausgesetzt wird ein eingerichteter Zephyr-Workspace mit passendem SDK, `west`, dem Raspberry-Pi-Pico-HAL und dem Projekt unter `apps/pico-zephyr-winkeyer`. Die folgenden Pfade entsprechen dem Linux-Aufbau von DL2DBG.

```bash
cd ~/Dokumente/zephyrproject
source .venv/bin/activate
cd apps/pico-zephyr-winkeyer
west build -p always -b rpi_pico -d build .
```

Nach erfolgreichem Build liegt die fertige Datei unter **`build/zephyr/zephyr.uf2`**. Für einen inkrementellen Build nach einer reinen C-Änderung genügt `west build -d build`. Nach Änderungen an Board, Overlay oder Konfiguration erneut sauber bauen.

Bei eingehängtem BOOTSEL-Laufwerk unter Ubuntu

```bash
cp build/zephyr/zephyr.uf2 "/media/$USER/RPI-RP2/"
```

**Für eine neue Ausgabe** die Versionskennung `HAMLAB_VERSION` in [src/panel.h](src/panel.h) einmal ändern. Begrüßung, Shell und JSON verwenden denselben Wert. Danach neu bauen und die Nummer am Gerät prüfen. Die für die Ausgabe verwendeten Modulstände lassen sich mit `west manifest --freeze > west-frozen.yml` festhalten.

**Prüfung der Watchdog-Konfiguration** bei einem Linkfehler wie `__device_dts_ord_76`

```bash
grep -E 'CONFIG_WATCHDOG=|CONFIG_WDT_RPI_PICO=' build/zephyr/.config
grep -n 'wdt0' app.overlay
```

Beide Kconfig-Optionen müssen im gebauten System auf `y` stehen. Im Projekt aktiviert `CONFIG_WATCHDOG=y` in `prj.conf` das Subsystem, `&wdt0` im Overlay das Gerät. Die Ordinalnummer hängt vom Build ab.

### Einstellungsspeicher prüfen und zurücksetzen

Bei `flash=-17` hat der Pico Daten gefunden, die er nicht als eigenen gültigen Einstellungsblock erkennt. Das können Reste einer anderen Firmware oder beschädigte Einstellungen sein. Der Keyer läuft weiter. Normales Speichern bleibt gesperrt.

1. Am originalen Pico mit 2 MiB Flash das Funkgerät abstecken, WinKey-Programme schließen und den Keyer in Ruhe lassen. Auf dem Diagnoseport `cw status` prüfen. Für den Reset müssen `interface=winkey`, `WK open=0` und `CMD TX=0` gelten.
2. **Nur lesen** mit `cw flash`. A beginnt bei `0x1FE000`, B bei `0x1FF000`. EMPTY bedeutet leer, VALID gültige Einstellungen, FOREIGN unbekannte oder beschädigte Daten, ERROR einen Lesefehler. Bei ERROR zuerst die Ursache klären.
3. `cw factoryreset` zeigt nur einen Hinweis. **Nur wenn die Daten entbehrlich oder gesichert sind**, löscht `cw factoryreset confirm` den Inhalt beider Einstellungssektoren einschließlich unbekannter Daten. Die Versorgung dabei nicht unterbrechen.
4. Mit `cw flash` beide Sektoren auf EMPTY prüfen. Für Werkseinstellungen den Pico neu starten, ohne vorher S zu geben. Bis dahin bleiben die bisherigen Werte im RAM. Nach dem Neustart `cw status` prüfen. Mit `cw cmd s` lassen sich die gewünschten Werte erneut speichern.

Leere Sektoren werden übersprungen. Der Keyer liest beide Blöcke vor dem Löschen und kontrolliert danach jedes gelöschte Byte. Bei einem Fehler kann ein Sektor bereits leer sein. Dann erneut `cw flash` prüfen. Der Vorgang ist kein vollständiges Löschen des Pico.

**Speicher und USB-Kennung** · Die letzten 8 KiB des 2-MiB-Flash sind für zwei Einstellungsblöcke vorgesehen. Beim Erweitern des Projekts den Bereich `0x1FE000–0x1FFFFF` freihalten. Er wird nicht automatisch als Partition reserviert. Die USB-Kennung `2fe3:0004` ist die Zephyr-Testkennung des Laboraufbaus. Für die Zuordnung mehrerer Geräte zusätzlich Seriennummer und Interface verwenden.

<a name="konzept"></a>

## 3 · Wie der Keyer arbeitet und was wir gemessen haben

### Eine Taste für das Tempo, ein ganzes Menü im Paddle

Am Anfang stand ein einfacher Wunsch. Der PC sollte Text an einen Pico schicken und der Pico sauber morsen. Beim Betrieb am Tisch stellte sich eine zweite Frage. Warum für eine kleine Tempokorrektur die Hand vom Paddle nehmen und in einem PC-Menü suchen?

Darum liegt die häufigste Einstellung auf dem kurzen Tastendruck. Seltenere Funktionen werden als Morsezeichen eingegeben. Der lange Druck öffnet CMD schon nach 600 ms, während der Finger noch auf dem Taster liegt. Die Bestätigung bleibt lokal und ist bei eingeschaltetem Ton hörbar. Damit kann man auch bei freigegebenem KEY-Ausgang durch das Menü gehen, ohne die Kommandos auf dem Band zu senden.

Das Bedienkonzept greift Ideen aus dem [Iambic Keyer für ESP32 von DL2DBG](https://github.com/ukagit/iambic-keyer-esp32-touchpad) auf. Auf dem Pico genügen normale Kontakte. Beim Zusammenspiel von Paddle und PC haben wir uns am Verhalten des [K3NG CW Keyers](https://github.com/k3ng/k3ng_cw_keyer) orientiert. Für PC-Programme implementiert der Pico einen Teil des WinKey-Protokolls. Die Zephyr-Shell ist die eigene Bedien- und Diagnoseschnittstelle. Eine K3NG-CLI ist nicht implementiert.

### Was macht Zephyr während eines Morsezeichens?

[Zephyr](https://www.zephyrproject.org/) ist ein Echtzeitbetriebssystem für Mikrocontroller. Ein **Thread** ist eine Aufgabe mit eigenem Programmablauf. Beim Multitasking teilt Zephyr die Rechenzeit zwischen den ausführbaren Threads auf. Wartet eine Aufgabe auf einen Zeitpunkt oder auf eine Nachricht, kann eine andere arbeiten.

Ein Beispiel aus dem Keyer macht das anschaulich. Bei 60 WPM dauert ein Punkt 20 ms. Der Pico setzt GP15 bei freigegebenem TX auf HIGH und plant die fallende Flanke. Bis dahin wacht der CW-Thread in kurzen Abständen auf, prüft Paddle und USB und gibt dazwischen Rechenzeit frei. In diesen Pausen kann das Display neue Zeichen zeichnen oder das Terminal eine Diagnosezeile ausgeben.

**Drei Threads übernehmen die eigentliche Keyer-Anwendung.** Dazu kommt die von Zephyr bereitgestellte Shell.

| Aufgabe | Zuständigkeit |
|---|---|
| CW-Hauptthread · `main` | Liest Paddle und Taster, verarbeitet WinKey oder die Bridge, plant die Tastflanken, steuert KEY und PTT und bedient den Watchdog |
| OLED-Thread · `screen_thread` | Empfängt Zeichen, zeichnet Text und Status, überträgt geänderte Bildbereiche per I²C und legt das Display bei Inaktivität schlafen |
| Diagnose-Thread · `trace_task` | Wartet auf WinKey-Ereignisse und formatiert sie für `cw debug`, sobald welche vorliegen |
| Zephyr-Shell | Nimmt auf dem zweiten USB-Port die `cw`-Befehle entgegen. Menükommandos reicht sie an den CW-Hauptthread weiter |

Warum bekommt die Diagnose einen eigenen Thread? Der CW-Thread legt für jedes mitgeschnittene Byte nur einen kurzen Datensatz in eine Warteschlange mit 256 Plätzen. Ist sie voll, zählt er den fehlenden Eintrag und arbeitet weiter. Auf die Textausgabe am Terminal muss er dabei nicht warten. Genauso läuft der I²C-Transfer zum OLED außerhalb der zeitkritischen Tastschleife.

Für den Sinus gibt es keinen eigenen Audio-Thread. PWM und DMA geben die vorbereiteten Werte aus. Ein Interrupt stößt das Nachfüllen des freien Blocks an. Auch der Watchdog hat bewusst keinen eigenen Fütterungs-Thread. Würde dieser unabhängig weiterlaufen, könnte er einen Stillstand der CW-Steuerung verdecken.

### Wer bestimmt den Takt?

| Betriebsart | Was der Pico bekommt | Wer die Tastzeiten bestimmt |
|---|---|---|
| Paddle | DIT- und DAH-Kontakte | Iambic-Logik des Pico |
| WinKey oder `cw send` | Text und Einstellungen | Zeitsteuerung des Pico |
| DTR/RTS-Bridge | Zustände zweier USB-Steuerleitungen | PC-Programm |

Beim Zusammendrücken beider Paddles wechseln sich Punkt und Strich ab. Wird während eines Elements losgelassen, merkt sich Modus B das zusätzliche Gegenelement. Der Unterschied zu Modus A ist beim Geben eines C besonders gut zu fühlen.

Für das Standardtempo gilt **Punktdauer in Millisekunden = 1200 / WPM**. Bei 18 WPM sind das 66,666… ms. Zephyr arbeitet in diesem Aufbau mit 10.000 Ticks pro Sekunde. Ein Punkt dauert also rechnerisch 666⅔ Ticks. Wenn man jedes Element einzeln rundet, summiert sich der Fehler.

Die Zeitsteuerung in [src/engine.h](src/engine.h) trägt den Divisionsrest zum nächsten Intervall weiter. Sie berechnet die nächste Flanke von einem fortlaufenden Zeitplan aus. Eine kleine Verspätung eines Threads verschiebt dadurch nicht automatisch alle folgenden Zeichen. Bei der Gewichtung verschiebt sich die fallende Flanke, der nächste Einsatz bleibt auf dem Zeitraster.

<a name="breakin"></a>

### Der kniffligste Fehler saß zwischen zwei Sendepuffern

Beim ersten Test mit QLog klappte fast alles. Die Software fand den Keyer, übernahm das Tempo und schickte Text. Ein Griff zum Paddle stoppte die Ausgabe. Beim nächsten Sendeversuch kamen aber nur zwei Zeichen. Erst das Aus- und Einschalten des CW-Keyers in QLog brachte die Verbindung wieder in Ordnung.

Auf dem zweiten USB-Port konnten wir verfolgen, was der PC nach dem Abbruch wirklich schickte. Der Pico hatte seinen Puffer geleert. QLog wartete noch auf Echos von Zeichen, die der Pico wegen des Abbruchs gar nicht mehr senden würde. Der Test mit der angepassten QLog-Version begrenzte die Zahl ausstehender Echos auf zwei und setzte den Zähler beim Break-in zurück.

Ein Ausschnitt aus dem erfolgreichen Wiederholungstest, aus Sicht des Pico gelesen:

```text
2713082 RX 41 A TEXT
2713082 TX C4 . BUSY
2713082 RX 42 B TEXT
2713562 TX 41 A CHAR ECHO
2713565 RX 43 C TEXT
2714005 TX C6 . BUSY BREAKIN
2714402 TX C6 . BUSY BREAKIN
2714402 TX C0 . READY
2723472 RX 31 1 TEXT
2723472 TX C4 . BUSY
2723472 RX 32 2 TEXT
```

Die nächste Zeile **12345678** lief vollständig durch, ohne die Sitzung neu zu öffnen. Der Test bezieht sich auf den lokal angepassten QLog-Stand auf Basis von v0.55.1. Die Änderung an QLog ist separat von der Pico-Firmware. Ob sie in einer bestimmten QLog-Ausgabe enthalten ist, muss für diese Ausgabe geprüft werden.

| PC-Programm | Beobachtung im Versuch |
|---|---|
| QLog | Automatische Erkennung im Testaufbau, Text und Tempo. Wiederanlauf nach Paddle-Abbruch mit angepasstem Treiber bestätigt |
| flwkey 1.2.4 | Text, Tempo und Tune getestet. Lokale Tempoänderungen über die Pot-Funktion. Die Anwendung kann nach Break-in weiteren Text aus ihrem eigenen Puffer liefern |
| Fldigi | Text und Tempo funktionierten. Beim untersuchten `READ failed` zeigte Linux wiederholt erfolgreiche Abfragen mit null verfügbaren Bytes. Die Meldung allein belegt keinen USB-Defekt |

Die Firmware meldet bei Host Open die Protokollrevision 23. Sie verarbeitet unter anderem Echo-Test, Statusabfrage, Zeichen-Echo, Geschwindigkeit, Pause und Clear. Die Revisionsantwort ist keine Zusage vollständiger Hardwarekompatibilität. Details stehen in [src/wk.h](src/wk.h). Der Pico kann seine eigene Warteschlange löschen. Was ein Programm danach neu sendet, entscheidet das Programm.

### Warum der Keyer zwei Tonausgänge hat

Der passive Piezo war bei einem Versuch plötzlich deutlich leiser. Das Oszilloskop zeigte den Grund. Die hochfrequente PWM für den gefilterten Sinus war für den Piezo ungeeignet. Der bekam daraufhin einen eigenen Ausgang direkt mit der gewünschten Tonfrequenz.

| GP12 · Piezo | GP10 · Sinus |
|---|---|
| Direkte Rechteckschwingung, z. B. 700 Hz | Digitale Sinuserzeugung mit 31.250 Abtastwerten/s |
| 100 % Lautstärke entsprechen 50 % Tastgrad | PWM-Träger standardmäßig 125 kHz |
| In Pausen LOW | Externer Tiefpass für das analoge Signal |
| `cw volume` | `cw sinevol` und `cw edge 0` bis `cw edge 10` in ms |

Beim Sinus hörten wir zunächst gelegentlich ein Knacken. Heute liefert DMA die vorbereiteten PWM-Werte in zwei abwechselnden Blöcken. Ein Block enthält 32 Sinus-Abtastwerte und dauert rund 1,024 ms. Beim Standardträger entsprechen ihm 128 PWM-Wörter. Die Pufferung betrifft den Mithörton. Die Tastleitung GP15 hat ihren eigenen Zeitplan.

Im Versuchsaufbau wurde der Sinus hinter zwei RC-Tiefpassstufen beurteilt. Ausgangspunkt war eine Stufe mit 1 kΩ und 100 nF. Die zweite Stufe verringerte die hörbaren Störungen weiter. Die mögliche Beteiligung der USB-Versorgung am Restgeräusch haben wir nicht isoliert gemessen.

Mit `cw edge 5` lässt sich die Hüllkurve über 5 ms anheben und absenken. Das wirkt nur auf den lokalen Sinus. Die HF-Hüllkurve erzeugt der Transceiver. Wer ausschließlich den Piezo nutzt, kann mit `cw sine off` nach dem Ausklingen auch den PWM-Träger auf GP10 abschalten.

Für Entwickler sind [src/sine_dma.inc](src/sine_dma.inc) und [src/audio.h](src/audio.h) die Einstiegspunkte. Die Implementierung belegt DMA-Kanäle 10 und 11 sowie DMA IRQ 1 exklusiv. PIO wird dafür nicht benötigt.

### Was passiert bei einem Fehler?

- **Start und Reset** · GP15 und GP16 werden früh auf LOW gesetzt. TX muss bewusst freigegeben werden. Ein gedrückter CMD-Taster überspringt die Begrüßung. In `cw status` bedeutet `GP2=1` einen gedrückten Taster.
- **CW-Thread hängt** · Der CW-Thread bedient den Hardware-Watchdog etwa alle 100 ms. Bleibt die Bedienung aus, soll nach rund zwei Sekunden ein Reset erfolgen. Ein bereits aktiver Ausgang kann bis dahin aktiv bleiben.
- **USB-Verlust erkannt** · Die Firmware sperrt TX, schaltet KEY und PTT ab, beendet Tune und verwirft die WinKey-Sitzung. Sie beobachtet USB-Ereignisse und die fallende VBUS-Spannung an GP24. Ein eingefrorenes PC-Programm kann bei bestehender USB-Verbindung unerkannt bleiben.
- **Dauerpegel an der Bridge** · Die Grenzen liegen bei 5 s ununterbrochenem KEY und 60 s ununterbrochener PTT. Das sind Schutzgrenzen. Den normalen Vor- und Nachlauf bestimmt der PC.
- **Tune** · Lokales Tune per T ist auf 5 s begrenzt. Für das getrennte WinKey-Kommando KEY IMMEDIATE gilt in 1.0.0 eine Grenze von 100 s. Paddle oder `cw stop` bricht ab.

### Messprotokoll des DL2DBG-Aufbaus

Die folgenden Hardwarebeobachtungen stammen aus der Entwicklung bis 0.8.2. Die OLED-Erkennung und der Audio-Hauptschalter von 0.8.3 wurden zunächst mit simulierten Peripheriegeräten geprüft. Die Messung am Pico steht dafür noch aus.

Gemessen wurde mit einem Siglent SDS1202X-E auf der Pico-Seite. Für die CW-Zeiten lag der Tastkopf an GP15, für PTT an GP16. Die Tabelle nennt die Sollwerte und die am Gerät bestätigten Beobachtungen. Eine statistische Messreihe mit Einzelwerten liegt nicht vor.

| Prüfung | Ergebnis |
|---|---|
| Einschalten | Beim Einschaltversuch kein unerwünschter Trigger beobachtet |
| 18 WPM | Punkt 66,67 ms und Strich 200 ms am Scope bestätigt |
| 30 WPM | Punkt 40 ms bestätigt |
| 60 WPM | Punkt 20 ms, Strich 60 ms bestätigt. Kein Jitter am Scope sichtbar |
| Interne Zeitdiagnose | Bei der letzten O-Folge mit 60 WPM maximal 1 Tick Verspätung, entsprechend 100 µs. Das misst die Software, nicht den Jitter am Pin |
| Mithörton | Sinus hinter dem Filter beurteilt. Unterschiede der eingestellten Flanken deutlich sichtbar. Nach DMA-Umstellung kein Knacken mehr gehört |
| DTR/RTS | Testfolge Punkt–Strich–Punkt mit separater PTT am Scope bestätigt. Die 200 ms vor und nach KEY stammen aus dem Python-Test |
| Watchdog | CW-Thread absichtlich für 10 s blockiert. Wiederholte Resets beobachtet. Testblockade danach entfernt |
| USB-Datenverlust bei weiterlaufendem Pico | **Offen.** Umstecken auf eine andere Stromquelle startet den Pico neu. Das belegt keine Abschaltung bei isoliertem Verlust der Datenverbindung |
| PC817-Ausgänge | Im Aufbau vorhanden. Keine gesonderte Messreihe auf der Transceiverseite |

**Zum Nachmessen** · Funkgerät abstecken. An GP15 bei freigegebenem TX mit `cw speed 60` und `cw send "HHHHHHHHHH"` die positiven Pulsbreiten prüfen. Danach `cw send "OOOOOOOOOO"` für die Striche. Die Pause zwischen zwei Elementen beträgt 20 ms, die zwischen zwei Buchstaben 60 ms. Vor dem Wechsel zur Bridge TX wieder sperren.

Der mitgelieferte [Bridge-Test](tools/bridge_scope.py) benötigt Python und pyserial. Nach `cw interface dtr` und `cw ptt rts` auf der Shell im Linux-Terminal starten.

```bash
python3 tools/bridge_scope.py --port /dev/ttyACM0 --ptt
```

Das Programm wartet bei geöffnetem Port. Jetzt erst TX freigeben, `armed=1` prüfen und im Terminal Enter drücken. Erwartet werden 200 ms Vorlauf, 60/180/60 ms KEY mit jeweils 60 ms Pause und 200 ms Nachlauf. PTT bleibt insgesamt rund 820 ms aktiv. Vor dem Schließen mit `cw stop` sperren.

### Wer weiterbauen möchte

Der Quellstand enthält 20 C-Tests für den Entwicklungsrechner. Sie prüfen unter anderem Zeitrechnung, Paddle-Logik, Protokoll, Anzeige, gespeicherte Werte und simulierte Fehlerfälle. Im Projektverzeichnis mit einem C-Compiler ausführen.

```bash
(
  set -e
  tmp=$(mktemp -d)
  trap 'rm -rf "$tmp"' EXIT
  for test in tests/*.c; do
    cc -Wall -Wextra -Werror "$test" src/morse.c -o "$tmp/test"
    "$tmp/test"
    printf 'OK  %s\n' "$test"
  done
)
```

**Rückmeldungen aus dem Funkbetrieb sind willkommen.** Besonders interessant ist, wie andere Logprogramme auf Paddle-Break-in reagieren. Für einen reproduzierbaren Bericht genügen oft Programm und Version, die Ausgabe von `cw status`, der gesendete Testtext und einige Zeilen aus `cw debug on` vor und nach dem Abbruch. Bitte persönliche QSO-Inhalte vor dem Teilen entfernen.

**73 de DL2DBG**

## Lizenz

Eigener Projektcode © 2026 DL2DBG, veröffentlicht unter [Apache-2.0](LICENSE). Für Zephyr und weitere eingebundene Komponenten gelten deren jeweilige Lizenzen. Siehe [NOTICE](NOTICE).

## QSO-Training ab 1.0.2

Ersttest ohne angeschlossenen Sender. Auf der Zephyr-Shell im Leerlauf eingeben.
Für GP10 den vorhandenen Tiefpass und Audioeingang verwenden.

```text
cw interface winkey
cw trainer on
cw output sine
cw edge 5
cw trainer local 700 18 70
cw trainer remote 850 20 60
cw trainer status
cw send "PARIS"
```

Nach dem Ausklingen am Paddle PARIS geben. Jetzt sollten 700 Hz bei
18 WPM zu hören sein. Für das nächste QSO im Leerlauf umstellen.

```text
cw trainer remote 580 17 45
cw send "PARIS"
```

Nach Ende der Ausgabe mit `cw trainer off` beenden. TX bleibt aus.
Im Training sperrt die Firmware GP15 und GP16. Nach Neustart ist der
Trainer aus. Vor jeder Sitzung Status prüfen. Der Trainer hält beide
Profile nur im RAM. Die Werte sind Hz (200–1500), WPM (5–60) und
Pegel (0–100 Prozent). Bei Fehlern erst den Status lesen und im
Leerlauf erneut setzen. WinKey-Text und Shell-Text verwenden remote,
Paddle verwendet local. Paddle Echo wird wie bisher vom WinKey-Host
aktiviert. Das normale Tempo und die normalen Pegel bleiben separat.
Tonweg, Audio-Hauptschalter und Flanke gelten gemeinsam. Änderungen
dieser allgemeinen Einstellungen bleiben nach trainer off bestehen.
