# SYNCHRO: Plan für die Schlussdokumentation (Stand 29.11.2026)

Format: Word (.docx), Englisch, Stil wie der Zwischenbericht, viele Grafiken. Abgabe 01.12.2026. Es wurde noch nichts erstellt ausser den KiCad-Exporten in `Docs/Grafiken_KiCad/`.

---

## 1. Was ich in KiCad geprüft habe (Booster v3.0 und Zentrale)

Exportiert in `Docs/Grafiken_KiCad/`: Schema-PDF und PCB-SVG beider Boards, BOM als CSV, DRC-Berichte.

### Booster v3.0
- Platine 71.17 x 67.36 mm, 2 Lagen. Schema und PCB stimmen in Bauteilzahl und Werten überein (28 BOM-Zeilen).
- Leistungsstufe L6203 (Multiwatt-11), 2x 470 uF, 3x 22 nF, R6 10 Ohm, TVS SMAJ16CA, PTC MF-R185 am Eingang.
- Überstromschutz: Shunt R1 = 0.1 Ohm, Komparator LM393, Schwelle aus R3 = 24k / R4 = 1k an 5 V = 0.2 V, also 0.2 V / 0.1 Ohm = **2.0 A**. NOR-Latch **74HC02 (DIP-14, U5)**, Reset-Taster SW1 mit R11 10k, Testpunkt J4 (/SENSE).
- Galvanische Trennung: 2x 6N137 (U2, U3) mit 1N4148 und 1.2k Vorwiderständen, 100 nF an der Ausgangsseite.
- Eigene 5-V-Versorgung R-78E5.0-0.5, Netzteil-Hinweis im Schema: Mean Well LRS-350-15, LED-Anzeigen D4 (Betrieb) und D5 (Enable).
- DRC jetzt: 31 Meldungen (3 Fehler "starved thermal", 28 Warnungen: isolierte Kupferinseln 13, Silkscreen 14), 0 unverbundene Netze.

### Zentrale
- Platine 84.505 x 90.22 mm, 2 Lagen. Schema und PCB stimmen überein (12 R, 12 C, 8 Booster-Stecker, 20 BOM-Zeilen).
- **Kein J11 mehr** (nur J1 USB-B, J2 bis J9 Booster, J10 DC-Buchse).
- DCC aus dem ESP32-S3 (RMT) auf zwei 74VHCT541 (IC1, IC2), die je ein Signal (A, B) auf 8 Booster-Stecker verteilen. Jeder XH-Stecker führt Signal A, Signal B, +5V_Z, GND.
- 6 Taster: SW1 = EN (Reset), SW2 = BOOT, SW3 bis SW6 = Benutzertasten (IO6 bis IO9). 6 LEDs: D2 bis D5 = Benutzer-LEDs (IO10 bis IO13), D6 = 3.3 V, D7 = 5 V.
- Versorgung: 12 V (J10) auf R-78E3.3-0.5 und R-78E5.0-1.0; USB 5 V über PMEG3010ER auf AZ1117-3.3.
- DRC: 99 Meldungen (65 Fehler, 34 Warnungen), fast alle am Thermal Pad des ESP32 (U1): Vias mit 0.2 mm Bohrung (Regel: min. 0.3 mm), Abstand 0.05 statt 0.2 mm, Lötstopp-Brücken. 16 Warnungen betreffen nur die nicht eingebundene Bibliothek "SYNCHRO_Library". 1 "unverbunden": zwei GND-Pads des Thermal Pads (praktisch ein Netz).

---

## 2. Korrekturen gegenüber dem Zwischenbericht

| Zwischenbericht | Stand jetzt |
|---|---|
| Latch 74LVC2G02 | **74HC02 DIP-14** |
| Booster v2.0, nicht aufgebaut | **v3.0**, 5 bestellt, 1 aufgebaut und funktionsfähig |
| 4 Taster, LEDs D2 bis D5, J11 | **6 Taster, 6 LEDs**, J11 entfernt |
| "C6/C7 Snubber" | Im Schema sind C5/C6 die 22-nF-Bootstrap-Kondensatoren des L6203, der Snubber ist R6 + C7 (vor dem Schreiben gegen Schema und Datenblatt prüfen) |
| "nicht getestet" | Lok-Test läuft, Kurzschlussschutz und 6N137-Trennung getestet, Einschaltproblem gefunden und behoben |
| Firmware nicht im Repo | `SYNCHRO_DCC_Testsoftware_v1.0` und `synchro_esp32.ino` vorhanden |
| README: RS485, USB-C | Gebaut: Single-Ended mit 74VHCT541, USB-B |

---

## 3. Offene Punkte, die ehrlich im Bericht stehen müssen (oder du vorher klärst)

1. **Zentrale-PCB ist bestellt, nicht aufgebaut.** Formulierung im Bericht: "Function verified on an ESP32 development board with identical DCC generation and the same H-bridge stage; the Zentrale PCB (ordered 24.11.2026) will be assembled and tested before the final presentation." Ich schreibe nicht, die PCB sei getestet.
2. **Gerber-Stand prüfen.** Booster: Gerber.zip 21.10. um 07:59, PCB danach noch einmal gespeichert um 08:19. Zentrale: Gerber 24.11. 10:29, PCB 10:39. Falls nach dem Export noch etwas geändert wurde, entsprechen die bestellten Platinen nicht ganz dem PCB-Stand. Bitte kurz mit der Bestellbestätigung vergleichen.
3. **Booster-Schema wurde am 03.11. geändert**, also nach den Gerbern. Was war das (nur Doku oder Schaltungsänderung)? Das gehört in das Kapitel "Version history".
4. **Zentrale DRC**: Der DRC-Fehlerblock am ESP32-Thermal-Pad (0.2-mm-Vias) im Kapitel "Known limitations" kurz erklären. Meines Wissens liegt die Mindestbohrung bei JLCPCB im Standardprozess bei 0.3 mm, ein Blick auf die Bestellbestätigung lohnt sich.
5. **PTC und Schwelle**: Die elektronische Schwelle (2.0 A) liegt knapp über dem PTC-Haltestrom (1.85 A laut BOM). Als bewusste Auslegung beschreiben (Elektronik schnell, PTC als Reserve), nicht verschweigen.
6. **Einschaltproblem** (Auslösung beim Einschalten, Fix 100 nF an J4): Ich nehme es als kurzes Problemkapitel auf (zeigt Problemanalyse und Können). Sag Bescheid, wenn es raus soll.
7. **Modul**: Nur im Ausblick, "not implemented". Anforderungen M-04 und O-05 im Soll/Ist als "not met, planned".
8. **Kosten**: Die Gesamtkalkulation (CHF 351.50, Mouser-Richtpreise) wird als Schätzung bezeichnet, die echte Bestellliste kann später ergänzt werden.

---

## 4. Gliederung (ca. 25 bis 30 Seiten) mit Grafiken

| Kap. | Inhalt | Grafiken |
|---|---|---|
| Title, TOC, Abstract | 1 Seite Zusammenfassung | |
| 1 Introduction | Ausgangslage, Ziel, Umfang, Pflichtenheft-Auszug | G1 Systemübersicht (gebaut / getestet / geplant farbig) |
| 2 System architecture | Browser, WLAN, ESP32, Zentrale, Booster, Gleis; Entscheidungen (Single-Ended statt RS485, 12-V-Direkteinspeisung) | G2 Signalfluss, G3 Entscheidungsbaum |
| 3 DCC basics | Kurzfassung der DCC-Doku (Bit, Paket, Adresse, Timing); Details im Anhang | G4 Bit-Zeitdiagramm (58/100 us), G5 Paketaufbau |
| 4 Hardware: Zentrale | Schema, Versorgung, Signalverteilung, Bedienelemente, Layout, J11 entfernt | K1 Schema, K2 PCB, G6 Versorgungsbaum, G7 Pin-Belegung |
| 5 Hardware: Booster v3.0 | Leistungsstufe, Trennung, Überstromschutz mit Rechnung, Schutzbauteile, Layout | K3 Schema, K4 PCB, G8 Blockschaltbild Schutzschleife, G9 Schwellenwert-Diagramm |
| 6 Simulation | LTSpice-Versionen, was sie gezeigt haben | G10 Simulationsplot (aus den LTSpice-Dateien) |
| 7 Software | ESP32-Firmware, RMT, Protokoll, Web-App, Anleitung zum Anpassen | G11 Software-Architektur, G12 Nachrichtenablauf (hello/ping/power/estop/loco), G13 Dateikarte der Web-App |
| 8 Commissioning and tests | Testaufbau, Lok-Rampentest, Einschaltproblem und Fix, Kurzschlusstest, Trennung | G14 Testaufbau, G15 Rampenprofil, G16 Ablauf Einschalttest hart/sanft, deine Fotos |
| 9 Requirements review | Soll/Ist je Anforderung mit Nachweis | G17 Soll/Ist als Ampeltabelle |
| 10 Costs | Kalkulation als Schätzung | G18 Kostenverteilung |
| 11 Version history | Booster v1.0 bis v3.0, Zentrale, was sich warum änderte | G19 Zeitleiste |
| 12 Conclusion and outlook | Fazit, kurze Reflexion, Ausblick inkl. Modul-Konzept | G20 Roadmap |
| Appendix | Schemas, Layouts, BOM, Protokoll, Datasheet-Liste, Quellen | K1 bis K4 in voller Grösse |

K = KiCad-Export, G = von mir erstellte erklärende Grafik. K1 bis K4 und BOM liegen schon vor. Die Zwischenbericht-Kritik ist abgedeckt: DCC-Bitstream (Kap. 3), Protokoll (Kap. 7), HTML anpassen (Kap. 7), J11 (Kap. 4), Datasheet-Dateinamen (Anhang und Aufräumen).

Bewertungsbezug: Zielerreichung (30) = Kap. 9, Komplexität (20) = Kap. 2, 5, 7, 8, Wissen/Können (10) = Rechnungen in Kap. 3, 5, Richtigkeit (10) = Korrekturen aus Abschnitt 2.

---

## 5. Zeitplan bis 01.12.

| Wann | Was |
|---|---|
| Heute Abend | Du beantwortest die offenen Fragen unten, legst Fotos in `Fotos/` |
| Montag 30.11. | Ich erstelle Grafiken G1 bis G20 und schneide Schema-Ausschnitte aus K1 und K3, schreibe die Kapitel und baue das Word-Dokument, du schaust Entwürfe an |
| Dienstag 01.12. | Korrektur, Zahlen-Check (alle Werte aus KiCad gegengeprüft), Export als .docx und Abgabe |

## 6. Aufräumen (später, Zeitdruck beachten)

Ich habe auf deinem PC keine Shell und kann Dateien nur schreiben, nicht verschieben. Vorschlag zum selbst Verschieben (2 Minuten im Explorer), jeweils in einen Ordner `archiv` im selben Unterordner:
- `Hardware/SYNCHRO_Booster/`: `v1.0`, `v2.0`, `v2.0 - Kopie`, `v2.0_FlipFlop_only`, `vClaude` nach `Hardware/SYNCHRO_Booster/archiv/`
- `Software/`: `Modelleisenbahn-Steuerungssoftware` nach `Software/archiv/`
- Datasheets umbenennen: `l6201.pdf` zu `L6203.pdf` (zuerst prüfen, ob es wirklich das L6203-Datenblatt ist), Vishay-Dateien nach Bauteil (z. B. `SMAJ16CA.pdf`)
- README korrigieren (kein RS485 und kein USB-C): mache ich nach der Abgabe, falls du willst

Nebenwirkung der Analyse: Der DRC hat `Hardware/SYNCHRO_Booster/v3.0/SYNCHRO_Booster_drc_violations.json` überschrieben und `Hardware/SYNCHRO_Zentrale/SYNCHRO_Zentrale_drc_violations.json` neu angelegt. Das sind nur Berichtsdateien, keine Projektdaten. Es wurde nichts gespeichert, die KiCad-Projekte wurden ohne Speichern geschlossen.

---

## 7. Letzte Fragen (kurz)

1. Einverstanden mit der Formulierung zur Zentrale (Punkt 1)? ->
2. Stimmen die gelieferten Booster mit dem Gerber-Stand vom 21.10. überein, und was war die Schema-Änderung vom 03.11.? ->
3. Welche 3 bis 5 Fotos kannst du heute oder morgen früh machen (Booster aufgebaut, Testaufbau mit Lok, Oszilloskop falls möglich)? ->
4. Titelseite wie Zwischenbericht: "Jonas Henz, AGS Basel, BÜP, Autumn Semester 2026", Datum 01.12.2026? Klasse oder Ausbildungsbetrieb angeben? ->
5. Kosten als "estimate" mit CHF 351.50 übernehmen? ->
6. Einschaltproblem im Bericht lassen (Empfehlung) oder weglassen? ->
