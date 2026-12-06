# SYNCHRO: Planung Projektdokumentation (Stand 29.11.2026)

Zweck: Du beantwortest unten die kurzen Fragen (Antwort direkt hinter `->` eintragen, oder einfach "ja/nein/Zahl"). Danach kann ich daraus den Gliederungsplan und später die Dokumentation bauen. Es wird nichts erstellt, bevor die Fragen geklärt sind.

---

## 1. Aktueller Stand (was ich im Ordner gefunden habe)

### Termine
- Projektzeitraum laut Pflichtenheft: Woche 35 (24.08.2026) bis Woche 51 (Dezember 2026)
- M5 (Woche 51): Soll/Ist-Vergleich, Archivierung aller Schemas und Codes, Schlusspräsentation an der AGS
- Heute: Sonntag 29.11.2026 (Woche 48), also noch rund 3 Wochen

### Bewertung des Zwischenberichts (Vorlage für den Schlussbericht)
| Kriterium | Note | Kritik |
|---|---|---|
| Darstellung | 5.5 | gut, Blockschemata helfen |
| Nachvollziehbarkeit | 5 | DCC-Bitstream fehlte, J11 nicht erwähnt, serielles Protokoll fehlte, Anleitung zum Anpassen der HTML-Seite fehlte |
| Vollständigkeit | 5.5 | Dateinamen in `Datasheets/` sollen zum Bauteilnamen passen |
| Zielerreichung | 6 | Niveau passt, originelle Idee |

Schon erledigt: DCC-Bitstream (`DCC_Protokoll_Dokumentation.docx`), Browser-ESP32-Protokoll (`esp32/PROTOKOLL.md`).
Noch offen: J11 erwähnen, Datasheet-Dateinamen, Anleitung zum Anpassen der Web-App.

### Anforderungen und Erfüllungsgrad
| Nr. | Anforderung | Stand |
|---|---|---|
| M-01 | Zentrale empfängt Befehle über Standardschnittstelle | Web-App und WebSocket vorhanden |
| M-02 | Zentrale erzeugt Steuerstrom und gibt ihn an Booster | RMT auf GPIO4/5, Lok-Test lief (mit Test-ESP32, nicht mit Zentrale-PCB?) |
| M-03 | Booster liefert stabile Spannung und Signal | L6203, Lok fährt |
| M-04 | Modul dekodiert Signale und führt Aktionen aus | nicht begonnen |
| O-01 | Kurzschlussschutz | LM393 + NOR-Latch, löst beim Einschalten aus, 100 nF an J4 hilft |
| O-02 | Galvanische Trennung | 6N137 |
| O-03 | Spike-Schutz | TVS + PTC |
| O-04 | Statusanzeige und Reset | LEDs, Taster SW1 |
| O-05 | Universelle Ausgänge am Modul | nicht begonnen |

### Hardware
- Zentrale: ESP32-S3-WROOM-1-N8R8, 2x 74VHCT541 an J2 bis J9, Versorgung 12 V (R-78E3.3-0.5, R-78E5.0-1.0) plus USB-LDO
- Booster v3.0: L6203, 0,1 Ω Shunt, LM393 mit Schwelle ca. 2 A, 74HC02-Latch, Mean Well LRS-350-15, PTC MF-R185
- Einschalt-Problem: Schutz löst beim Einschalten aus, Fix 1 (100 nF über J4) gelötet, sieht besser aus
- Noch möglich: 10 µF über R11, R3 auf 18k (2,6 A) oder 15k (3,1 A)
- Simulation: LTSpice-Dateien bis V1.3, DCC_Booster_Test, Draft1/2

### Software
- Lok-Test: PlatformIO `SYNCHRO_DCC_Testsoftware_v1.0`, ESP32 WROOM-32D, DH10C-3 Adresse 3, Rampentest und Einschalttest laufen
- Web-App: React/Babel-Dateien in `Software/SYNCHRO_Software` (neuer, mit `esp32-link.js`) und `Software/Modelleisenbahn-Steuerungssoftware` (älter)
- ESP32-Firmware: `synchro_esp32.ino` mit WebSocket (Port 81), Watchdog 3 s, eigenes WLAN "SYNCHRO"

### Kosten
- `SYNCHRO_Projekt_Gesamtkosten_Kalkulation.xlsx`: CHF 351.50 (1 Zentrale, 5 Booster, 1 Prototyp), Stand Mitte September
- Bestellliste (CSV) ist aktueller und kennt Lieferprobleme (22 µF 1210 bei Mouser nicht lieferbar)

### Probleme im Ordner (müssen wir lösen)
1. v3.0: BOM, Schema-PDF und 2D-Bild haben dieselbe Dateigrösse wie v2.0, also vermutlich nicht aktualisiert
2. v3.0: 33 DRC-Meldungen (3 Fehler, 30 Warnungen), Stand 20.10.
3. Sechs Booster-Ordner (v1.0, v2.0, v2.0 - Kopie, v2.0_FlipFlop_only, v3.0, vClaude)
4. Zwei Web-App-Ordner, mehrfach `dcc.h` und `main.cpp`
5. README beschreibt RS485/MAX485 und USB-C, gebaut ist Single-Ended und USB-B
6. Zwischenbericht ist veraltet (v2.0, "nicht getestet", Wi-Fi-Link, 74LVC2G02 statt 74HC02)
7. Modul undefiniert, Kosten ohne Modul
8. `esp32/README.md` sagt "nicht an Hardware getestet", widerspricht dem Lok-Test; Pin-Angaben (GPIO 25/26/27) passen nicht zum Lok-Test (IO13/IO12)
9. Repo enthält Build-Müll (`.pio`, Backups, `.history`, `unimportant/`)
10. Keine Messwerte, Oszilloskop-Bilder oder Fotos der aufgebauten Boards im Ordner

---

## 2. Fragen

### A. Vorgaben der Schule
1. Gibt es ein offizielles Raster oder Vorlage für die Schlussdokumentation? (ja / nein) ->
2. Falls ja: Wo liegt es, oder kannst du es in `Docs/` legen? ->
3. Seitenzahl oder Umfang vorgegeben? (z. B. 15 bis 25 Seiten) ->
4. Abgabeform: Word, PDF, gedruckt, GitHub-Link? ->
5. Sprache des Schlussberichts: Deutsch oder Englisch? ->
6. Wann ist die Abgabe genau (Datum)? ->
7. Wann ist die Schlusspräsentation (Datum, Dauer in Minuten)? ->
8. Muss die Bewertung wieder in Teilnoten erfolgen (wie beim Zwischenbericht)? Falls bekannt, welche Kriterien? ->
9. Braucht es ein Lernjournal, eine Reflexion oder ein Arbeitsjournal? ->

### B. Endstand der Hardware
10. Welcher Booster ist der Endstand? (v3.0 / anderer) ->
11. Sind die Booster-Boards v3.0 bestellt oder aufgebaut? Wie viele? ->
12. Ist die Zentrale-PCB bestellt, aufgebaut und getestet? (nicht bestellt / bestellt / aufgebaut / getestet) ->
13. Wenn die Zentrale noch nicht läuft: Reicht dir der Test mit dem ESP32-Devboard als Nachweis, und wird das in der Doku so erklärt? (ja / nein) ->
14. Läuft der Überstromschutz nach dem 100-nF-Fix zuverlässig? Wie oft getestet? (zum Beispiel 10 von 10 Einschaltungen) ->
15. Hast du den Kurzschlussschutz mit einem echten Kurzschluss getestet? (ja / nein / geplant) ->
16. Ist die galvanische Trennung (6N137) im Aufbau getestet? (ja / nein) ->
17. Wie wird bei v3.0 der Latch genannt: 74HC02 oder 74LVC2G02? ->
18. Was ist J11 auf der Zentrale, und was soll die Doku dazu sagen? (Pinbelegung, Zweck) ->

### C. Modul
19. Was machst du mit SYNCHRO_Modul? (a) weglassen und als offenen Punkt ausweisen, (b) nur Konzept beschreiben, (c) noch bauen) ->
20. Wenn (b) oder (c): Was soll es steuern? (Weichen, Signale, Servos) ->

### D. Software
21. Welche Web-App ist die aktuelle? (`SYNCHRO_Software`) ->
22. Läuft die Web-App mit der ESP32-Firmware zusammen auf echter Hardware? (ja / nein / teilweise) ->
23. Welche Firmware gilt als Endstand: `synchro_esp32.ino` oder `SYNCHRO_DCC_Testsoftware_v1.0`? ->
24. Läuft auf der Zentrale (ESP32-S3) schon Firmware? (ja / nein) ->
25. Welche Pins gelten wirklich für die H-Brücke (GPIO 25/26/27 oder IO13/IO12/Enable)? ->
26. Willst du in der Doku eine kurze Anleitung "Web-App anpassen" (Farben, Loks, Gleisplan)? (ja / nein) ->

### E. Messungen und Material für den Bericht
27. Hast du Oszilloskop- oder Logic-Analyzer-Bilder vom DCC-Signal? (ja / nein / kann ich machen) ->
28. Hast du Fotos der aufgebauten Boards und des Testaufbaus mit Lok? (ja / nein) ->
29. Hast du Messwerte zum Einschaltstrom oder zur Auslöseschwelle? (ja / nein / kann ich machen) ->
30. Gibt es ein Video der fahrenden Lok? (ja / nein) ->
31. Sollen die LTSpice-Simulationen in den Bericht? Welche Version ist die wichtigste? ->

### F. Kosten
32. Wie viele Boards wurden wirklich bestellt (Zentrale / Booster / Prototyp)? ->
33. Gilt die Kalkulation (CHF 351.50) noch, oder soll ich aus der Bestellliste einen Ist-Stand rechnen? ->
34. Welche Kosten gehören in den Bericht (nur Elektronik, oder auch Gehäuse, Netzteil, Druck)? ->
35. Wurde etwas auf Rechnung der Schule oder der Firma bezahlt? (nur falls gefragt) ->

### G. Aufräumen und Abgabe
36. Darf ich die alten Booster-Versionen (v2.0 - Kopie, v2.0_FlipFlop_only, vClaude) in einen Ordner `archiv/` verschieben? (ja / nein) ->
37. Darf die ältere Web-App `Modelleisenbahn-Steuerungssoftware` ins Archiv? (ja / nein) ->
38. Soll `.pio`, `.history` und `-backups` aus der Abgabe verschwinden (bleiben lokal)? (ja / nein) ->
39. Soll das README korrigiert werden (kein RS485, USB-B, aktueller Stand)? (ja / nein) ->
40. Dateinamen in `Datasheets/` an Bauteilnamen anpassen (zum Beispiel `l6201.pdf` zu `L6203.pdf`, die beiden Vishay-Dateien umbenennen)? (ja / nein) ->
41. Was ist `l6201.pdf` genau, ist es das richtige Datenblatt zum verbauten L6203? ->

### H. Was dir am wichtigsten ist
42. Was soll der Leser nach dem Bericht unbedingt verstanden haben? (ein Satz) ->
43. Was ist dein grösster Stolz am Projekt? ->
44. Was lief nicht wie geplant und soll ehrlich in den Bericht? ->
45. Was würdest du als Nächstes verbessern (Ausblick)? ->

---

## 3. Vorläufige Gliederung (wird nach deinen Antworten angepasst)

1. Titelblatt, Inhaltsverzeichnis, Kurzfassung
2. Ausgangslage, Ziel, Anforderungen
3. Systemarchitektur und Entscheidungen
4. DCC-Grundlagen (Kurzfassung, Rest im Anhang)
5. Hardware: Zentrale (inkl. J11), Booster v3.0 (Überstromschutz mit Rechnung, Latch, Trennung)
6. Simulation
7. Software: Firmware, DCC-Erzeugung, Protokoll, Web-App, Anpassungsanleitung
8. Inbetriebnahme und Tests (Lok-Rampentest, Einschaltproblem und Fix, Messwerte)
9. Soll/Ist-Vergleich, offene Punkte
10. Kosten
11. Fazit und Ausblick
12. Anhang: Schemas, Layouts, BOM, Protokoll, Datasheet-Liste, Quellen, Reflexion

## 4. Zeitplan
| Wann | Schritt |
|---|---|
| Diese Woche (48) | Fragen beantworten, Ordner aufräumen, v3.0 neu exportieren (BOM, Schema-PDF, Bilder, Gerber), DRC neu laufen lassen |
| Woche 49 | Messungen, Fotos, Kosten bereinigen |
| Woche 50 | Bericht schreiben, Soll/Ist-Tabelle, Korrekturlesen |
| Woche 51 | Präsentation, Archiv als sauberes Release |
