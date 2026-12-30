# HamLab 0.5.4 – Pico RP2040
GP14 DIT, GP13 DAH, beide potentialfrei gegen GND. Interne Pull-ups.
GP12 über 1 kOhm an passiven hochohmigen Piezo gegen GND.
Kein Lautsprecher, kein aktiver Summer direkt am Pin. GP15 (Pin 20) ist KEY, aktiv HIGH nach Freigabe mit I.
cw status zeigt die aktuellen Kontakte (1 gedrückt) und den letzten PWM-Fehler.
cw tone 700 oder cw tone 0 (stumm), cw speed 18, cw send "CQ", cw stop.

## Iambic-Test
Nach Reset gilt Modus A, 18 WPM, 700 Hz. Für den Vergleich zuerst cw speed 10.
GP13 halten, während des ersten Strichs GP14 dazudrücken und beide vor
Strichende lösen. Mit cw mode a bleibt es beim Strich. Mit cw mode b folgt
ein Punkt. Beide gehalten wechseln ab. Ein einzeln angetipptes Gegenpaddle
wird während des Elements und der Pause gespeichert. Abfrage etwa jede
Millisekunde, ohne zusätzliche Entprellung. Sehr kurze Impulse können entfallen.
Modus und Tempo wechseln ab dem nächsten Paddle-Element, Text behält sein Tempo.
cw stop bricht ab. Nach manuellem Stopp Kontakte lösen.
Paddle bricht Texte ab. ACM0 verwendet jetzt ein binäres WinKey-Teilprotokoll.

## Zeitprüfung
Absolute Zephyr-Termine mit Restübertrag. cw status zeigt mit max late die
größte beobachtete Verspätung beim Aufwachen am Ende eines Intervalls der
letzten Folge. Ein Tick entspricht bei 10000 Hz 100 Mikrosekunden.
Dies erfasst weder GPIO- noch PWM-Latenz vollständig. Am Siglent GP12 gegen
GND messen. Bei cw speed 10 und cw send "A" sind 120 ms Ton, 120 ms Pause
und 360 ms Ton zu erwarten. Die Tonphasen begrenzen die Messauflösung.
Hosttests im Projektordner

    for t in tests/*.c; do cc -Wall -Wextra -Werror "$t" src/morse.c -o /tmp/cwtest && /tmp/cwtest || break; done

## Build
Im Projektverzeichnis mit aktivierter Zephyr-Umgebung ausführen

    west build -p always -b rpi_pico -d build .
    ls build/zephyr/zephyr.uf2

Pico mit gedrücktem BOOTSEL verbinden. UF2 auf RPI-RP2 kopieren.
Das ersetzt die bisherige Firmware. Nach dem Neustart beide Ports ermitteln.

    ls -l /dev/serial/by-id/ /dev/serial/by-path/
    python3 -m serial.tools.miniterm /dev/ttyACM1 115200

Portnummern können variieren. Die Shell zeigt nach Enter einen Prompt.

## WinKey-Labortest (ACM0, 1200 8N1)
ACM0 in picocom schließen, Paddle freigeben, Shell auf ACM1 offen lassen.
python3 tools/wk_test.py /dev/ttyACM0
Test setzt 18 WPM und Modus A, prüft Abbruch und CQ DL2DBG. Bei cw tone 0
bleibt der Piezo stumm. Nach Close bleiben Tempo und Modus erhalten.

Hex-Befehle nach K1EL Winkeyer2 Handbuch https://www.k1elsystems.com/files/WinkeyUSBman.pdf
00 04 xx Echo, 00 02 Open (emulierte Revision 23), 00 03 Close.
Geöffnet: 02 ww Tempo 5..60, 0E mm Modus (Bit 4 A, sonst B bei Bit 5=0,
Bit 2 Zeichenecho), 15 Status, 0A Hostpuffer löschen und Hosttext stoppen.
Status C0 bereit, C4 Hosttext aktiv, C5 zusätzlich XOFF. 96 Zeichen Puffer,
Überlauf verwirft weitere Zeichen. A-Z, a-z, Ziffern und Leerzeichen.
Bei unvollständigem Befehl Parserpause über 1 s zum Zurücksetzen.
Nur Teilprotokoll. Teilweise Auswertung von 0x0F, keine automatische
Rückstellung bei Portverlust, keine separate PTT.
Hosttext wartet bei laufendem Handbetrieb oder Shelltext. cw stop beendet
die aktive Ausgabe. Für die ersten Versuche nur das mitgelieferte Skript verwenden.

## 0.3.1 – Fldigi beobachten
ACM1 mit picocom öffnen, cw debug on eingeben, erst dann Fldigi mit ACM0
verbinden. Kurz warten, CQ senden, cw debug status und cw debug off.
Alternativ bei geschlossenem Fldigi tools/wk_test.py wie oben starten.
Der Monitor ist beim Booten aus. Das Protokoll auf ACM0 bleibt unverändert.

Spalten: Millisekunden seit Boot, RX vom PC / TX zum USB-Treiber, Hexbyte,
druckbares Zeichen oder Punkt, Interpretation des Parsers, Dezimalwert.
!! kennzeichnet einen Parameter-Timeout mit dem betreffenden Befehlscode.
ignored bedeutet, dass unsere Firmware das Byte oder den Befehl ignoriert.
TX bestätigt keine Zustellung an Fldigi. Leere Leseversuche auf dem PC
und CAT-Daten anderer Ports sind unsichtbar.
256 Ereignisse Puffer. trace lost zählt verworfene Diagnoseeinträge seit
Einschalten, WK dropped dagegen verlorene Textzeichen. RX/TX seit Boot.
off verwirft noch ausstehende Monitorzeilen. Bei Timingmessungen ausschalten.

## 0.3.3 – FLWKey und Fldigi
0F übernimmt nach dem 15. Parameter Iambic A/B, Swap, serielles Echo,
WPM, Poti-Grenzen, Ton und Gewichtung. Der letzte Parameter darf FF sein.
Tempo 0 verwendet den aktuellen Wert im Poti-Fenster. Kein eigener Drehgeber.
01 Ton, 02 Tempo, 03 Gewicht, 09 Tonfreigabe und 0E Modus funktionieren
auch einzeln. GP12 folgt der Tonfreigabe. Neue Host-Einstellungen können
lokale Einstellungen überschreiben. Weight 50 ist neutral, bei 55 verlängert
sich jede Tastung um 0,1 Punktzeiten und die folgende Pause verkürzt sich.
Keine Speicherung über Neustart. Keine PTT, KEY, Farnsworth,
variable Ratio, Kompensation oder automatische Zeichenabstände am Paddle.
Kontrolle über cw status und cw debug on auf dem Shell-Port.
Bei geschlossenem FLWKey und Fldigi testet python3 tools/wk_test.py /dev/ttyACM0
den Wechsel von 22 WPM ohne Echo auf 18 WPM mit Echo über 0F.

## 0.3.4 – Tune im Leerlauf
FLWKey Tune sendet bei Verwendung von Key Immediate 0B 01 bzw. 0B 00.
LED und GP12 (wenn Ton freigegeben). Bei TX ON tastet GP15. Keine separate PTT.
Stop über Tune aus, cw stop, Paddle, Clear, Host Close oder nach 100 s.
Portverlust ohne Close kann bis zum Timeout unbemerkt bleiben.
Während Tune wird Hosttext verworfen. Test nur im Leerlauf.

## 0.4.0 – Paddle Echo
FLWKey am WinKey-Port öffnen und Paddle echo aktivieren. cw status auf dem
Shell-Port zeigt PaddleEcho=1, Zeichenzahl seit Boot und letztes Zeichen.
cw debug on, dann mit dem Paddle DL2DBG K geben. Erwartet werden
PADDLE SOURCE (C2), PADDLE ECHO (ASCII), READY (C0) je Zeichen im Leerlauf.
Ab Version 0.5.2 unterbricht ein Paddle-Kontakt die Textausgabe.
Bit 6 in 0E oder im Modusbyte von 0F ist unabhängig vom seriellen Echo (Bit 2).
Bei ausgeschaltetem Paddle Echo oder geschlossenem Host bleibt die Ausgabe aus.
A–Z, 0–9 sowie / . , = + ? werden erkannt. Unbekannte Folgen ergeben ?.
Nach 2 Punktzeiten Stille wird ein Zeichen ausgegeben, nach 5 genau ein
Leerzeichen, auch nach dem letzten Wort. Für 18 WPM etwa 133 und 333 ms.
Neue Textausgabe oder Tune verwirft noch nicht ausgegebene Paddle-Zeichen.

## 0.5.2 – Paddle Break-In
Test im Leerlauf mit cw speed 12 und cw send "CQ CQ CQ DE DL2DBG".
Während eines Strichs GP14 kurz antippen. Der Strich endet sofort bei
Erkennung, nach einer Elementpause folgt ein Punkt. GP13 ergibt einen Strich.
Die Abfrage erfolgt etwa jede Millisekunde. Sehr kurze Kontakte können entfallen.
Der erste erfasste Kontakt bleibt bis zur Übernahme gespeichert.
cw status zeigt BreakIn (aktuell) und count (seit Boot).
Für FLWKey mit Paddle Echo und cw debug on wiederholen.
Bei unterbrochenem PC-Text wird C6 gemeldet. Am Ende folgt wie bei K3NG
explizit C6 und direkt danach C0. cw breakin zeigt die feste Betriebsart.
Kein Hold und keine Freigabe per Cancel erforderlich. Ohne laufenden PC-Text
bleibt das Paddle-Echo bei C2/C0. Test mit cw debug on und langem FLWKey-Text.
Nach der Übernahme einen neuen Text senden. Bei Resttext am PC ggf. Esc.
Referenz https://github.com/k3ng/k3ng_cw_keyer/blob/master/k3ng_keyer/k3ng_keyer.ino#L11308-L11326
Das Ende wird am Pico per Pause erkannt, da kein PTT-Ausgang aktiv ist.
Der Pico leert seine Warteschlange und verwirft nachgelieferte Textzeichen
bis etwa fünf Punktzeiten nach der letzten Tastung. Spätere neue PC-Daten
können wieder starten, auch wenn sie aus einem noch laufenden Makro stammen.
Tune wird weiterhin nur abgebrochen. Keine KEY- oder PTT-Ausgänge.

## 0.5.3 – GP12 Sinus und Hann-Flanken (RP2040)
Nach Reset Sinus, 700 Hz, 75 Prozent Amplitude, 5 ms pro Flanke.
cw wave sine oder cw wave square, cw volume 0..100, cw edge 0..10 in ms.
Änderungen werden bei der nächsten Tastung eingelesen. Für den Vergleich
cw wave square und cw edge 0 wählen. FLWKey kann Frequenz und Mute ändern.
cw status zeigt die Einstellungen und PWM err. Der Nachklang läuft ab
Tastende, ohne die LED- oder Pausenzeiten zu verändern. Für 60 WPM und
hohe Gewichtung kurze Flanken wählen, sonst kann der Ton zwischen zwei
Elementen hörbar bleiben. Keine Speicherung über Reset.

GP12 liefert digitale PWM bei nominell 31,25 kHz, auch in Ruhe (50 Prozent).
Ein passiver Piezo wie bisher kann zum Hören dienen. Für die Darstellung
am Oszilloskop das Signal tiefpassfiltern. Der Ton ist kein analoger
DAC-Ausgang. PWM-Slice 6 und der PWM-Interrupt sind exklusiv reserviert.
Pico 2020 RP2040. Der IRQ läuft nur während des Tons und der Ausblendung.
Bitte cw status (max late, PWM err) und USB-Verhalten während der Ausgabe
prüfen. Die Hörprobe zeigt den synthetischen Basisbandton ohne Piezo und PWM.

## 0.5.4 – getrennte Tonausgänge für Pico RP2040
GP12 (Pin 16, PWM6A) passiver Piezo wie bisher, GP10 (Pin 14, PWM5A)
Sinus-PWM zum Tiefpass und Kopfhörerverstärker. GND Pin 13.
Keine niederohmigen Kopfhörer direkt anschließen. Beide Ausgänge liefern
in Ruhe 50 % PWM bei 31,25 kHz. Für den Verstärker Gleichanteil abtrennen.
Beide PWM-Slices 5 und 6 sind reserviert. GP11 und GP13 bleiben GPIOs.

    cw output buzzer
    cw volume 75
    cw sinevol 30
    cw output both
    cw tone 700
    cw edge 5
    cw send "DL2DBG"
    cw output sine
    cw status

Start mit buzzer. volume regelt ausschließlich den Buzzer, sinevol nur
den Sinus (0 bis 100 Prozent). Tonhöhe, Mute und Hann-Flanken gemeinsam.
Änderungen ab nächster Tastung. cw wave square und cw wave sine bleiben
als Aliase erhalten. Sinus liegt jetzt immer auf GP10. Kein Flash-Speichern.
Menü und OLED sind noch nicht Teil dieser Version.
