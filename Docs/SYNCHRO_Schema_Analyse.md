# SYNCHRO: Detaillierte Schema-Analyse (Stand 29.11.2026)

Grundlage: KiCad-Netzlisten, aus den Schemas exportiert (`Docs/Grafiken_KiCad/*_netlist.xml`), dazu bei der Zentrale die Pad-Netze direkt aus der PCB-Datei (Stand 24.11.2026) und die Datenblätter L6201/L6202/L6203 und 6N137.

---

## A. Booster v3.0

### A.1 Funktion in einem Satz
Ein galvanisch getrenntes DCC-Signalpaar (A und B) wird über zwei Optokoppler auf die Leistungsseite gebracht und steuert die L6203-Vollbrücke an. Ein Shunt mit Komparator und NOR-Latch schaltet die Brücke bei Überstrom selbstständig ab.

### A.2 Signalweg (Netz für Netz)
| Schritt | Verbindung |
|---|---|
| Eingang | J3 (XH 4-polig): Pin 1 +5V_Z (**auf dem Booster nirgends angeschlossen**), Pin 2 DCC_Signal_A, Pin 3 DCC_Signal_B, Pin 4 GND_Z |
| Optokoppler Kanal A | DCC_A, R7 1.2k, 6N137 U2 Pin 2 (LED-Anode), Pin 3 (LED-Kathode) auf GND_Z; D1 (1N4148) antiparallel zur LED als Rückwärtsschutz |
| Ausgang Kanal A | U2 Pin 6 (Open-Collector), R10 4.7k nach +5V, Pin 7 (Enable) und Pin 8 (VCC) auf +5V, C11 100 nF, Pin 5 auf GND1. Der 6N137 **invertiert**. Ergebnis: Booster_Signal_A an L6203 IN1 (Pin 5) |
| Kanal B | identisch (R8, D2, U3, R9, C12), Ergebnis Booster_Signal_B an IN2 (Pin 7) |
| Leistungsstufe | L6203: Pin 2 VS = +15V, Pin 6 GND = GND1, OUT1 (Pin 3) und OUT2 (Pin 1) an J1 (Gleis). Zusammen mit der Eingangsinversion ist die Gleispolarität nur vertauscht, das stört DCC nicht (bipolares Signal) |
| Bootstrap | C5 (22 nF) zwischen OUT1 und CBOOT1 (Pin 4), C6 (22 nF) zwischen OUT2 und CBOOT2 (Pin 8) |
| Snubber | R6 10 Ohm in Reihe mit C7 22 nF **über den Ausgängen** OUT1 und OUT2 |
| Überspannungsschutz | D3 (SMAJ16CA, bidirektional) über OUT1/OUT2 |
| VREF | Pin 9 mit C4 10 nF gegen GND1 (laut Datenblatt empfohlen) |

Die Isolationsgrenze verläuft zwischen GND_Z (Zentrale-Seite, Optokoppler-Eingänge) und GND1 (alles andere). Auf dem Booster gibt es keine Verbindung zwischen beiden Netzen, auch +5V_Z wird nicht verwendet.

### A.3 Versorgung
- J2 (Schraubklemme "Power_Input") nimmt das Netzteil (Mean Well LRS-350-15) auf, dann PTC F1 (MF-R185-2-99), dann SW2.
- SW2 ist eine dreipolige Schraubklemme für einen externen Umschalter. Pin A ist +15V, B und C sind zusammengelegt und liegen hinter dem PTC. Der Schalter trennt also nur das Netzteil vom Booster (Silkscreen ON/OFF).
- +15V versorgt VS der L6203, 2x 470 uF (C2, C3), C8 10 uF/50 V und den Wandler PS1 (R-78E5.0-0.5).
- PS1 liefert +5V für LM393, 74HC02, Ausgangsseite der 6N137, Pull-ups, LED D4 (Betrieb, R12 1k) und LED D5 (R13 1k).

### A.4 Überstromschutz (Herzstück)
1. **Messen:** R1 (0.1 Ohm) liegt zwischen L6203 SENSE (Pin 10) und GND1. Der Strom beider Low-Side-Transistoren fliesst durch R1, also wird in beiden Halbwellen gemessen. C1 (100 nF) liegt direkt parallel zu R1 (praktisch ohne Filterwirkung).
2. **Vergleichen:** SENSE geht über R2 (1k) an den invertierenden Eingang (Pin 2) des LM393 (/SENSE, Testpunkt J4). Der nichtinvertierende Eingang (Pin 3) liegt an einem Teiler aus R3 24k (nach +5V) und R4 1k (nach GND1): 5 V x 1k / 25k = **0.2 V**. Schwelle: 0.2 V / 0.1 Ohm = **2.0 A**.
3. **Komparator-Ausgang** (Pin 1, Open-Collector, R5 4.7k nach +5V): normal HIGH, bei Überstrom LOW. Der zweite Komparator ist stillgelegt (Eingänge auf GND bzw. +5V). Keine Hysterese, die liefert der Latch.
4. **Latch (74HC02, U5):** Gatter 3 (Eingänge beide am Komparator) arbeitet als Inverter, liefert bei Überstrom HIGH (= SET). Gatter 1 und 2 sind gekreuzt gekoppelt zu einem NOR-SR-Latch:
   - ENABLE = NOR(SET, Y2)
   - Y2 = NOR(ENABLE, RESET)
   - RESET = Taster SW1 nach +5V, mit R11 10k gegen GND1
   Gatter 4 ist unbenutzt (Eingänge auf GND).
5. **Wirkung:** ENABLE (L6203 Pin 11) geht LOW, die Brücke ist gesperrt, und der Zustand bleibt gespeichert, bis SW1 gedrückt wird. D5 (Kathode an ENABLE) leuchtet **bei LOW**, ist also die **Störungs-LED**. D4 ist die Betriebs-LED.
6. **Zeitverhalten:** Mit dem nachgerüsteten 100 nF an J4 bildet R2 (1k) mit C einen Tiefpass: tau = 100 us, Grenzfrequenz 1.6 kHz. Bei 4 A (0.4 V) kommt die Schwelle nach etwa 70 us, bei 2.2 A nach etwa 240 us. Das ist unter 1 ms und liegt im Bereich der DCC-Halbperiode (58 us bis 100 us). Ohne diesen Kondensator gibt es keine Entstörung, jede kurze Spitze löst aus.

### A.5 Erklärung des Einschaltproblems
Nach dem Einschalten laden sich die Kondensatoren im Lok-Decoder und der Motor läuft an. Dieser Strom fliesst durch R1 und überschreitet kurz 2 A, der Latch fällt in den Störungszustand. Beim Halten von SW1 folgt ENABLE direkt dem Komparator (RESET erzwingt Y2 = LOW). Ist der Einschaltstrom vorbei, bleibt ENABLE HIGH, und nach dem Loslassen läuft alles. Das deckt sich mit deiner Beobachtung. Es gibt keine Power-on-Reset-Schaltung, der Anfangszustand des Latches beim Einschalten ist nicht definiert.

### A.6 Beobachtungen
1. **6N137 Eingangsstrom knapp:** R7/R8 = 1.2k bei 5-V-Ansteuerung ergibt rund (5 V - 1.4 V) / 1.2k = 3 mA. Datenblatt: Schaltschwelle I_TH typisch 2 mA, **maximal 5 mA**. Es funktioniert im typischen Fall, aber ohne garantierten Spielraum. Mit 3.3 V Ansteuerung (z. B. direkt vom ESP32) wären es nur etwa 1.6 mA. Verbesserung: R7/R8 auf etwa 470 Ohm (ca. 7.5 mA).
2. **PTC und Schwelle:** F1 hält laut BOM 1.85 A, die elektronische Schwelle liegt bei 2.0 A. Bei Dauerlast zwischen 1.85 und 2 A kann der PTC zuerst reagieren. Als Auslegung beschreiben (Elektronik schnell, PTC als Reserve).
3. **TVS 16 V bei 15-V-Netzteil:** Geringer Abstand zur Ansprechspannung. Falls das Netzteil nachgestellt wird, beachten.
4. **Kein Soft-Start oder Blanking** nach dem Einschalten (siehe A.5). Möglichkeiten ohne Umbau: Firmware sendet zuerst Idle-Pakete ("sanft"), 100 nF an J4 (umgesetzt), 10 uF über R11 oder R3 anpassen (18k = 2.6 A, 15k = 3.1 A).

---

## B. Zentrale

### B.1 Funktion in einem Satz
Ein ESP32-S3 erzeugt das DCC-Signal (Kanäle A und B) und verteilt es über zwei 74VHCT541-Puffer auf bis zu 8 Booster. Dazu kommen Versorgung, USB-Programmierung und eine kleine Bedienoberfläche.

### B.2 Signalweg
- ESP32 IO4 = Z_Out_DCC_Signal_A, IO5 = Z_Out_DCC_Signal_B.
- IC1 (A-Kanal) und IC2 (B-Kanal): Alle acht Eingänge A1 bis A8 eines Bausteins sind zusammengelegt, die acht Ausgänge Y1 bis Y8 gehen je an einen Booster-Stecker (J2 bis J9, Pin 2 beziehungsweise Pin 3). OE1/OE2 liegen auf GND (dauernd aktiv).
- Der VHCT541 hat TTL-Eingangsschwellen und wird mit +5V_Z versorgt. Er pegelt damit die 3.3-V-Signale des ESP32 auf 5 V und liefert den Strom für 8 Optokoppler-LEDs je Kanal.
- Stecker J2 bis J9 (XH 4-polig): 1 = +5V_Z, 2 = Signal A, 3 = Signal B, 4 = GND. Das passt Pin für Pin zu J3 des Boosters (1:1-Kabel).

### B.3 Versorgung
| Quelle | Weg | Ziel |
|---|---|---|
| 12 V an J10 | C5/C10 10 uF, PS1 (R-78E3.3-0.5) | +3.3V (C6 10 uF) |
| 12 V an J10 | PS2 (R-78E5.0-1.0) | +5V_Z (C9 10 uF) für IC1, IC2, alle Booster-Stecker, LED D7 (R12 470) |
| USB VBUS (J1) | C11 10 uF, IC3 (AZ1117CH-3.3), C12 22 uF, D1 (PMEG3010ER) | +3.3V, nur wenn 12 V fehlt (Diode als ODER) |

USB-Daten: J1 D- an IO19, D+ an IO20 (native USB des ESP32-S3).

### B.4 Bedienelemente
- SW2 = BOOT an IO0, mit R2 10k nach +3.3V.
- SW3 bis SW6 an IO6 bis IO9, je 10k Pull-up nach +3.3V (R3 bis R6), Taste nach GND (aktiv LOW).
- LEDs D2 bis D5 an IO10 bis IO13 über 220 Ohm (aktiv HIGH). D6 = 3.3-V-Anzeige (R11 220), D7 = 5-V-Anzeige (R12 470).
- Strapping-Pins IO3, IO45, IO46 bleiben frei, IO35 bis IO37 (Octal-PSRAM) werden nicht benutzt. Die übrigen GPIOs (IO14 bis IO18, IO21, IO38 bis IO42, IO47, IO48) sind nicht herausgeführt, weil J11 entfällt.

### B.5 Gefundene Fehler (kritisch, bitte prüfen)
Die folgenden Punkte stimmen im Schema, in der Netzliste **und** in der PCB-Datei überein (Stand 24.11.2026).

1. **R1 (10k) liegt in Reihe mit dem 3V3-Pin des ESP32.** Pin 2 des Moduls hängt nur an C1, C2 und an R1. R1 verbindet diese Insel mit der Schiene +3.3V. Der Modul-Versorgungsstrom (typisch Zehntel Ampere, bei WLAN deutlich mehr) müsste durch 10 kOhm fliessen. Der ESP32 würde nicht starten.
2. **EN hängt direkt auf +3.3V, und SW1 liegt zwischen +3.3V und GND.** Beim Drücken von SW1 würde die 3.3-V-Schiene kurzgeschlossen. Ein Reset über EN ist nicht möglich. Offensichtlich war R1 als EN-Pull-up gedacht (mit C4 und SW1 als Reset-Beschaltung), und die Verdrahtung wurde am falschen Pin ausgeführt.

**Mögliche Korrektur ohne neue Platine**
- SW1 nicht bestücken.
- R1 durch 0 Ohm (oder eine Lötbrücke) ersetzen.
- Dann läuft der ESP32 mit dauerhaft aktivem EN, Reset durch Aus- und Einstecken, Flashen über USB mit gedrücktem BOOT (SW2) beim Einstecken.
- In Revision 2: EN über R1 an +3.3V, SW1 EN nach GND, C4 EN nach GND, 3V3-Pin direkt an +3.3V.

### B.6 Weitere Beobachtungen
- PS1 liefert maximal 500 mA, das ist für den ESP32-S3 mit WLAN knapp.
- Bei Versorgung nur über USB sinkt die Schiene wegen D1 auf rund 3.0 bis 3.1 V.
- Der +5V_Z-Pin wird vom Booster nicht gebraucht, die Boosterstecker liefern also unnötig 5 V.

---

## C. Konsequenzen für die Dokumentation
- Neues Kapitel **Design review and lessons learned** mit: (1) EN/3V3-Verdrahtung der Zentrale und Korrektur, (2) 6N137-Eingangsstrom, (3) Einschalt-Auslösung und Fix, (4) PTC gegen Schwelle. Das zeigt Problemanalyse und Können und macht den Bericht glaubwürdig.
- Die Aussage "Zentrale entspricht dem Devboard" gilt nur für die Signalerzeugung, nicht für die Beschaltung (EN/3V3). Das wird im Bericht ehrlich so getrennt.
- Datenblatt-Zuordnung: `l6201.pdf` ist das gemeinsame Datenblatt L6201/L6202/L6203 (richtig, nur umbenennen), `VISH-S-A0020287343-1.pdf` ist die SMAJ-Serie (TVS), `VISH-S-A0021262121-1.pdf` ist der 6N137.
