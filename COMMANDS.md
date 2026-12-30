# HamLab 1.0.0 – Bedienung am Paddle

[Vier Ausbaustufen, Schaltplan und Bedienung](README.de.md)

Ab 0.8.3 prüft der Keyer beim Start einmal die OLED-Adressen 0x3C und
0x3D an GP4/GP5. Ohne Antwort zeigt cw status ABSENT. cw oled off
sperrt die Anzeige, cw oled on gibt sie frei und sucht bei Bedarf neu.
cw oled 0 deaktiviert dagegen nur den Ruhetimer. cw cmd o schaltet beide
Audioausgänge gemeinsam um, ohne die Tonwegauswahl zu vergessen.
cw cmd s speichert beide Schalter. Bei Audio master=OFF gilt nach dem
Ausklingen GP10 carrier OFF. Die TX-Freigabe bleibt unverändert.

GP2 im Leerlauf drücken und halten. CMD öffnet nach 600 ms bei noch gedrücktem Taster. Dann loslassen. Wenn CMD erscheint, genau
einen Buchstaben morsen und beide Paddles loslassen. Nach der Zeichenpause
wertet der Pico den Befehl aus. Ein Fragezeichen in der Kopfzeile bedeutet
eine ungültige Eingabe. Dann erneut geben. Nach 10 Sekunden ohne Eingabe
kehrt der Pico zum Betrieb zurück.

## Direktbefehle

Nach der Bestätigung ist der Pico wieder im Betrieb. Die Meldung bleibt
bis zum nächsten Paddle-Kontakt oder maximal fünf Sekunden sichtbar.
Für einen neuen Befehl GP2 erneut lang drücken.

| Zeichen | Wirkung |
|---|---|
| A / B | Iambic A bzw. B wählen |
| M | Aktuellen Modus anzeigen und als A oder B morsen |
| H | Gewichtung 50 %, Verhältnis 3,0 |
| O | Audio-Hauptschalter. OFF sperrt auch Quittungen, Sinustest und GP10-Träger |
| D | Unbekannte Zeichen im Betrieb auf dem OLED als Punkt-Strich-Folge zwischen Schrägstrichen anzeigen, maximal sechs Elemente |
| / | Übersicht der aktuellen Werte |
| S | Aktuelle Werte im Flash sichern. SAVE OK oder SAVE ERROR beachten |
| I | TX-Freigabe umschalten. Nach Neustart TX OFF |
| C | OLED-Text löschen (Pico-Erweiterung) |
| X | CMD verlassen |

## Einstellen

DIT verringert und DAH erhöht um jeweils einen Schritt. Zwischen den
Schritten loslassen. GP2 beendet die Einstellung. Werte gelten sofort.

| Zeichen | Wert | Schritt |
|---|---|---|
| W | 10 bis 50 WPM | 1 WPM |
| F | 200 bis 1500 Hz | 10 Hz |
| V | 0 bis 30 | 1 Stufe |
| L | Gewichtung 10 bis 90 % | 1 Prozentpunkt |
| R | DAH-Länge 1,3 bis 6,0 DIT | 0,1 DIT |

GP2 kurz drücken und loslassen öffnet W direkt.
Die Shell erlaubt weiterhin 5 bis 60 WPM. R ändert die Strichdauer bei
gleichbleibender DIT-Zeit. V regelt den gewählten Ausgang. Bei both
zeigt V den Buzzer-Wert und setzt beim Verstellen beide Ausgänge gleich.

## Abfragen

GP2 lang drücken, Fragezeichen (..--..) morsen, auf QUERY warten,
dann M, F, V, L, R, W, O, D oder I geben. Der Wert wird lokal gemorst
und angezeigt. Beispiel für das Tempo ist ? gefolgt von W (.--).

## Tune und TX

Zuerst I geben und die Bestätigung abwarten. Erneut GP2 lang drücken, T geben.
DAH startet, DIT stoppt, GP2 beendet. Nach fünf Sekunden Dauerton endet
das lokale Tune automatisch. I bleibt bis zum erneuten Umschalten oder
Neustart freigegeben. Bei TX OFF führt T zurück zum Betrieb.

GP15 (Pin 20) wird vor dem USB-Start als KEY-Ausgang auf LOW gesetzt.
I oder cw cmd i schaltet die Freigabe um. Bei TX ON tasten Paddle,
USB, cw send und Tune aktiv HIGH. Zum Prüfen zuerst nur am Oszilloskop
messen. Für den Anschluss an ein Funkgerät einen Tasttreiber verwenden.
Die Fünf-Sekunden-Grenze gilt nur für lokales T. CMD-Quittungen tasten
GP15 nicht. Keine direkte Verbindung zum Transceiver.

## Einstellungsspeicher prüfen und zurücksetzen

Bei `flash=-17` hat der Pico Daten gefunden, die er nicht als eigenen gültigen Einstellungsblock erkennt. Das können Reste einer anderen Firmware oder beschädigte Einstellungen sein. Der Keyer läuft weiter. Normales Speichern bleibt gesperrt.

1. Am originalen Pico mit 2 MiB Flash das Funkgerät abstecken, WinKey-Programme schließen und den Keyer in Ruhe lassen. Auf dem Diagnoseport `cw status` prüfen. Für den Reset müssen `interface=winkey`, `WK open=0` und `CMD TX=0` gelten.
2. **Nur lesen** mit `cw flash`. A beginnt bei `0x1FE000`, B bei `0x1FF000`. EMPTY bedeutet leer, VALID gültige Einstellungen, FOREIGN unbekannte oder beschädigte Daten, ERROR einen Lesefehler. Bei ERROR zuerst die Ursache klären.
3. `cw factoryreset` zeigt nur einen Hinweis. **Nur wenn die Daten entbehrlich oder gesichert sind**, löscht `cw factoryreset confirm` den Inhalt beider Einstellungssektoren einschließlich unbekannter Daten. Die Versorgung dabei nicht unterbrechen.
4. Mit `cw flash` beide Sektoren auf EMPTY prüfen. Für Werkseinstellungen den Pico neu starten, ohne vorher S zu geben. Bis dahin bleiben die bisherigen Werte im RAM. Nach dem Neustart `cw status` prüfen. Mit `cw cmd s` lassen sich die gewünschten Werte erneut speichern.

Leere Sektoren werden übersprungen. Der Keyer liest beide Blöcke vor dem Löschen und kontrolliert danach jedes gelöschte Byte. Bei einem Fehler kann ein Sektor bereits leer sein. Dann erneut `cw flash` prüfen. Der Vorgang ist kein vollständiges Löschen des Pico.

## Speichern und USB

Nur S schreibt. Der Code verwendet die letzten 8192 Byte des 2-MiB-Pico
(Offset 0x1FE000 bis 0x1FFFFF). Diesen Bereich für den Keyer freihalten.
Keine Partition wird automatisch reserviert. Bei fremdem Inhalt oder
ungültigen Daten werden weitere Schreibversuche blockiert. Mit cw status
den flash-Wert prüfen. Null bedeutet keinen erkannten Fehler.

Gespeichert werden Tempo, Modus, Tonhöhe, Stummschaltung, beide Pegel,
Ausgang, Flankenzeit, Gewichtung, Verhältnis, D und Paddle-Tausch.
TX startet immer aus. WinKey-Programme können Einstellungen nach dem
Verbinden überschreiben. Während CMD verwirft der Pico eingehenden
WinKey-Text. Deshalb das Menü bei ruhendem PC-Sendebetrieb benutzen.

## flwkey 1.2.4

Pot aktivieren, damit flwkey Änderungen vom Pico übernimmt. Der Pico
meldet lokale Tempoänderungen per Paddle und cw speed als Pot-Wert
bei offener WinKey-Sitzung. PC-Vorgaben werden nicht zurückgesendet.
Für 10 bis 50 WPM in flwkey Min WPM 10 und Rng WPM 40 wählen.
Außerhalb des eingestellten Bereichs bleibt eine Änderung lokal.
Mit cw debug on sieht man bei 19 WPM und Minimum 10 die Meldung TX 89.

## Historische Hinweise

Die nachfolgenden Entwicklungsnotizen beschreiben die jeweilige ältere Firmware. Für 1.0.0 gilt die README.

## 0.7.5 – Shell, OLED und Mithörton

Mit cw help alle Shellbefehle anzeigen. cw cmd und ein einzelnes Zeichen
rufen im Leerlauf dieselbe Funktion wie GP2 und Paddle auf. Groß- und
Kleinschreibung sind gleichwertig. Die Shell bestätigt die Annahme,
die eigentliche Antwort kommt wie am Paddle auf OLED und Mithörton.
Bei S auf SAVE OK oder SAVE ERROR warten.

- cw cmd a oder cw cmd b wählt den Modus. cw cmd m fragt ihn ab.
- cw cmd i schaltet die TX-Freigabe um. cw cmd t öffnet die Tune-Seite.
  Wie bisher startet erst DAH den Ton, DIT stoppt ihn.
- cw cmd o schaltet den Mithörton um, cw cmd d die Decoderanzeige.
- cw cmd w, f, v, l oder r öffnet die jeweilige Paddle-Einstellung.
- cw cmd h setzt Gewichtung und Verhältnis zurück. cw cmd s speichert.
- cw cmd / zeigt die Übersicht. cw cmd c löscht den Text.
- cw cmd ? und danach z. B. cw cmd w fragt das Tempo ab.
- cw cmd x beendet das Menü. cw stop bricht die Ausgabe ab.

cw oled 60 schaltet das OLED nach einer Minute Ruhe aus. Zum Test
cw oled 5 verwenden. cw oled 0 lässt die Anzeige an. Die Zeit gilt bis
zum Neustart. CW, GP2, Menü, neue Verbindung, WPM-Wechsel und bedienende
Shellbefehle wecken das Display ohne Verlust der ersten Eingabe.
cw status zeigt den Schlafzustand und weckt das Display nicht.

GP12 für passiven Piezo liegt nach der Abfallflanke auf LOW. Bei
cw volume 100 und cw edge 0 liefert er ein Rechteck mit Tonfrequenz.
Bei kleinerem Pegel oder während der Flanken ist PWM beabsichtigt.
GP10 bleibt für Sinus bei 50 Prozent PWM in Ruhe. Zum Vergleichen
cw output buzzer, cw tone 800, cw volume 100, cw edge 0 und cw send "TTT"
jeweils einzeln eingeben. Danach cw edge 5. Vorher mit cw status
Ausgang, Tonfrequenz, Pegel, Mute und TX-Freigabe prüfen.

## 0.7.6 – Direkter Buzzer auf GP12

GP12 nutzt PWM6A mit Teiler 16 direkt bei Tonfrequenz. 100 Prozent
Lautstärke bedeutet 50 Prozent Tastgrad, 50 Prozent Lautstärke bedeutet
25 Prozent Tastgrad. Der Pegelverlauf ist nicht linear. Bei null und in
Pausen bleibt der Ausgang LOW. Ohne gespeicherte Werte startet der
Buzzer mit 100 Prozent. Gespeicherte Einstellungen bleiben gültig.

GP10 nutzt PWM5A mit 31,25 kHz für den Sinus. Nur hier wirkt cw edge.
Die Angaben zur PWM am Buzzer in 0.7.5 sind damit überholt.

## 0.7.7 – Status und Tastanzeige

cw status json liefert eine JSON-Zeile auf der Diagnose-Shell. Echo,
Prompt und Debugmeldungen gehören nicht zum JSON. Bei automatischer
Abfrage nur Zeilen mit öffnender geschweifter Klammer auswerten.
Die Abfrage weckt das OLED nicht. volume und sinevol sind Prozent,
tone ist die eingestellte Frequenz in Hz. winkey zeigt die Host-Sitzung.

Im Arbeitsmodus sitzt oben rechts ein Rahmen mit 24 × 8 Pixeln.
Leer bedeutet Taste oben. Halb gefüllt bedeutet Taste unten mit TX OFF.
Voll bedeutet Taste unten mit TX ON. key_down folgt der LED, busy kann
auch in Zeichenpausen wahr bleiben. tx ist die Freigabe und gp15_enabled
die feste Einrichtung des physischen Ausgangs. Keine der Anzeigen misst HF.

## 0.7.8 – Sinusdiagnose

cw sinetest erzeugt für drei Sekunden nur auf GP10 einen lokalen Ton.
Es gelten die eingestellten Hz, sinevol und edge. Ausgangswahl und
Stummschaltung werden für diesen Test übergangen. Keine TX-Freigabe
erforderlich. Paddle oder cw stop beendet den Test. PC-Sendungen
während des Tests vermeiden, sie können danach abgearbeitet werden.

Nach dem Test zeigt cw status die Anzahl der gemessenen ISR-Aufrufe,
den größten Abstand in Mikrosekunden und die Anzahl der Abstände
über 48 µs. Sollabstand 32 µs. Der Test misst die ISR-Eintritte,
nicht die analoge Ausgangsspannung. Keine Messung im normalen Betrieb.

## 0.7.9 – PWM mit DMA auf GP10

Ersetzt die Messwerte von 0.7.8. GP10 bleibt PWM5A mit 31,25 kHz.
Zwei Blöcke mit je 32 Werten werden abwechselnd ausgegeben. DMA 10
schreibt auf PWM5 CC, DMA 11 startet den Folgeblock. Für diesen
RP2040-Build sind beide DMA-Kanäle und DMA IRQ 1 exklusiv reserviert.
Kein PIO, keine Änderung an der Beschaltung. GP12 bleibt PWM6A.
Die erste Ausgabe beginnt nach einem stillen Block von rund 1 ms.
Im laufenden Betrieb werden Änderungen beim Füllen des nächsten freien
Blocks übernommen. Beim Loslassen kann die Abfallflanke daher rund
1 bis 2 ms später beginnen. Diese Pufferung betrifft nur den Mithörton.

Für den Vergleich mit 0.7.8 nacheinander in der Zephyr-Shell eingeben

```text
cw tone 700
cw sinevol 80
cw edge 5
cw sinetest
```

Nach dem Ende cw status aufrufen. PWM err sollte 0 sein. Bei drei
Sekunden sind rund 2930 Blockstarts zu erwarten. max_us beschreibt
den größten Abstand der Block-Interrupts (nominell 1024 µs). over1536
zählt Abstände über 1536 µs. restarts_total zählt erkannte unerwartete
Neustarts seit dem Boot. Die Zähler messen keine einzelnen PWM-Zyklen.
Auch bei unauffälligen Werten ist eine Kontrolle am Oszilloskop sinnvoll.

Danach bei TX OFF mit cw output sine und cw send "VVV TEST" die
Tastflanken prüfen. Für den direkten Vergleich mit der LED empfiehlt
sich ein zweiter Oszilloskopkanal. Bei Problemen die vorherige UF2
wieder aufspielen. Für den Quellcode-Rückbau patch -R -p1 verwenden.

## 0.7.10 – Trägervergleich an GP10

Standard 125000 Hz. Für den Vergleich beim Bauen nach -- die Option
-DHAMLAB_PWM_HZ=62500 oder -DHAMLAB_PWM_HZ=31250 ergänzen.
GP15 ist ab 0.7.12 fest eingerichtet.
cw status zeigt die konfigurierte Trägerfrequenz. Die DDS bleibt bei
31250 Hz, ein Block bei 1,024 ms. Bei 125 kHz überträgt die DMA 128
Wörter pro Block. Die PWM hat bei 125 MHz Systemtakt 1000 Stufen.

Mit unverändertem RC-Glied und unveränderter Verstärkung zuerst
den Leerlauf nach dem Tiefpass messen, dann cw sinetest verwenden.
Bei fehlender Modulation ist der erwartete Spitze-Spitze-Rest am
unbelasteten 1 kOhm / 100 nF Filter bei 3,3 V und 50 Prozent Tastgrad
etwa 263 mV bei 31,25 kHz, 132 mV bei 62,5 kHz und 66 mV bei 125 kHz.
Danach mit cw status die DMA-Statistik kontrollieren.

## 0.7.11 – GP10 ohne PWM-Träger

- cw sine off entfernt den Sinus aus der aktuellen Auswahl. Aus both
  wird buzzer, aus sine wird off. GP12 behält seine bisherige Auswahl.
- cw sine on schaltet den Sinus wieder dazu.
- cw output buzzer wählt nur GP12. cw output off schaltet beide Töne ab.
- cw status zeigt GP10 carrier OFF nach dem Ausklingen.
- cw cmd s speichert die Auswahl. Bei abgeschaltetem Ton auf SAVE OK achten.

Der interne PWM-Zähler bleibt aktiv. Bei ausgeschaltetem Sinus wird der
Vergleichswert nach dem letzten DMA-Block null. GP10 liegt dann dauerhaft
auf LOW, auch während der Paddle-Bedienung. cw sinetest setzt eine aktive
Sinusauswahl voraus. Bei aktivem Sinus bleibt der Träger in den Pausen
erhalten. Beim Umschalten ändert sich der Gleichanteil am RC-Ausgang.
Die TX-Freigabe bleibt von allen Audio-Befehlen unabhängig.

## 0.7.12 – Begrüßung

Beim Start läuft einmal HAMLAB WINKEYER  0.8.0  73 DE DL2DBG durch
die untere Zeile. Die Statuszeile bleibt sichtbar. Taste, Paddle oder
CW-Ausgabe beenden die Begrüßung. Der Lauftext erzeugt keine Tastung.

## 0.8.0 – USB-Tastung

Nach Neustart gelten WinKey, PTT aus und TX OFF. Die Auswahl ist flüchtig.
WinKey-Programm schließen. Auf /dev/hamlab-debug im Ruhezustand eingeben:

    cw interface dtr
    cw ptt rts
    cw status

Alternativ cw interface rts und cw ptt dtr. Für Break-in am Funkgerät
genügt KEY allein (cw ptt off). Jede Interfacewahl löscht die PTT-Zuordnung.
Jede Änderung der Zuordnung schaltet TX aus. Mit cw interface winkey
zurückschalten und das WinKey-Programm neu verbinden.

Auf /dev/hamlab-keyer bestimmt der PC die Zeiten einschließlich PTT-Vorlauf
und Nachlauf. Hardware-Flusssteuerung ausschalten. Serielle Daten werden im
Brückenbetrieb verworfen. DT bzw. RT auf dem OLED bezeichnet die KEY-Leitung.
Paddles haben Vorrang. PTT folgt nur der zugeordneten USB-Leitung.
USB und die Abfrage im Millisekundenbereich können Zeitabweichungen erzeugen.

GP15 (Pin 20) KEY und GP16 (Pin 21) PTT sind aktiv HIGH, 3,3 V.
Nur mit passender Treiberstufe zum Funkgerät, z.B. Optokoppler passend
zu Spannung, Strom und Polarität des jeweiligen Eingangs. Kein RS232-Pegel.
Erst ohne Funkgerät am Oszilloskop gegen GND (Pin 18) testen.

    python3 tools/bridge_scope.py --ptt

Port bei TX OFF öffnen. Programme können beim Öffnen beide Leitungen setzen.
Bei valid=1 und inaktiven zugeordneten Leitungen mit cw cmd i TX einschalten
(Umschalter). Nach der Bestätigung cw status prüfen. Erst bei TX ON und
armed=1 Enter im Testprogramm drücken. Erwartet werden 200 ms PTT-Vorlauf,
KEY 60/180/60 ms mit 60 ms Pausen und 200 ms Nachlauf. Vor dem Schließen
cw stop eingeben. Beim erneuten Öffnen immer zuerst TX OFF sicherstellen.

Die Freigabe erfordert 100 ms Ruhe auf den zugeordneten Leitungen.
Bei TX OFF bleibt der Mithörton möglich. cw stop sperrt in der Brücke TX.
Bei erkanntem USB-Verlust, 5 s Dauertastung oder 60 s ununterbrochener
PTT schaltet die Brücke TX aus. Ein Programmabsturz muss keinen USB-Verlust
auslösen. Die Sperre ersetzt keine hardwareseitige Sendebegrenzung.

## 0.8.1 – Betriebssicherheit und Abnahme

Nur für den klassischen Raspberry Pi Pico (RP2040, ohne W). GP24 ist der
interne VBUS-Eingang. GP15 und GP16 werden früh auf LOW gesetzt.
Je 10 kOhm von GP15 und GP16 nach GND als externer Pulldown für eine
hochohmige, aktiv HIGH geschaltete Treiberstufe. Vor Firmwarestart,
im Bootloader und bei fehlender Versorgung entscheidet die Schaltung
über den Ausgangszustand. Auch die Funkgeräteseite des Treibers prüfen.

Der CW-Thread bedient den Hardware-Watchdog etwa alle 100 ms. Bleibt
der Thread hängen, ist nach nominal 2 s ein SoC-Reset vorgesehen.
Während dieser Zeit kann ein bereits aktiver Ausgang aktiv bleiben.
Kein automatisches Wiederherstellen der TX-Freigabe. Bei fehlgeschlagenem
Watchdog-Start bleibt TX gesperrt und die Anwendung startet nicht weiter.

Bei USB-Reset, Suspend, Dekonfiguration, gemeldeten Busfehlern oder
fallendem VBUS werden beide Ausgänge abgeschaltet und TX gesperrt.
Der CW-Thread verwirft den WinKey-Puffer und beendet Tune und die Sitzung.
WinKey neu verbinden und TX bewusst mit I freigeben. Standalone per
Paddle bleibt nach erneuter Freigabe möglich. Ein ruhender Datenstrom
oder ein abgestürztes PC-Programm ist kein sicher erkennbarer USB-Verlust.
cw status zeigt WDT, VBUS und einen Ereigniszähler seit dem Start.
Mehrere Ereignisse pro Verbindung einschließlich Enumeration sind normal.

Prüfung ohne angeschlossenen TRX, CH1 GP15, CH2 GP16, GND Pin 18.
1. Mit bekanntem Impuls zuerst die Triggerung prüfen. Single, steigende
   Flanke, etwa 1 V. Je Kanal Einschalten, RUN-Reset, BOOTSEL und
   USB-Neuanmeldung wiederholen. Keine positive Flanke erwartet.
2. Nach Boot cw status prüfen (WDT=2000ms, TX=0). Paddle betätigen.
   Mithörton darf hörbar sein, beide Pins bleiben LOW.
3. Bei unabhängig und korrekt versorgtem Pico WinKey verbinden, I aktivieren,
   langen Text senden, USB während KEY HIGH abziehen. Beide Pins sollen
   LOW bleiben, kein Fortsetzen nach Wiederanschluss. Mit Tune wiederholen.
4. Im DTR/RTS-Test (0.8.0) während PTT und KEY abziehen. Für mehr Zeit
   die drei Impulse im Testprogramm vorübergehend durch (1.0,) ersetzen.
   Abfallzeiten messen. Danach TX=0 und neue Freigabe prüfen.
5. Mit reiner USB-Versorgung prüft Abziehen nur den Stromausfall.
   Separat USB-Suspend bei weiter anliegender Versorgung prüfen.
6. Zum Watchdog-Nachweis nur im getrennten Laboraufbau eine Testkopie
   bauen. Unmittelbar nach atomic_set(&ready, 1); in main einmalig im
   Quelltext k_msleep(4000); ergänzen. Wiederkehrende Resets nach ungefähr
   zwei Sekunden erwartet. Danach per BOOTSEL die normale UF2 zurückspielen.
