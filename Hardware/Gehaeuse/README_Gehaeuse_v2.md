# SYNCHRO_Zentrale: Gehäuse v2 (Schnapphaken, ohne Schrauben)

Parametrisch in CadQuery (`gehaeuse_v2.py`, Parameter am Anfang). Basis: `SYNCHRO_Zentrale.kicad_pcb`.
Aussenmass 96,3 x 95,6 x 22,4 mm.

## Teile
| Datei | Inhalt | Druck |
|---|---|---|
| Gehaeuse_Unterteil | Boden, Wände, 3 Säulen mit Zentrierstift, 6 Auflageposten, Haken-Taschen, USB-B- und Hohlstecker-Öffnung, Antennenausschnitt | offen nach oben |
| Gehaeuse_Deckel | Deckel mit Lippe, 8 Schnapparmen, 3 Domen, 6 LED-Rohren, Ausschnitten für 8x XH, 6 Tasten, Lüftungsschlitzen, Beschriftung | umgedreht (Oberseite auf dem Bett) |
| Tastenkappen_x6 | 6 Kappen mit Flansch und Stössel | Oberseite auf dem Bett |

## Montage
1. Platine auf die 3 Säulen legen (Zentrierstifte in die Befestigungslöcher).
2. Tastenkappen von unten in die Deckellöcher stecken.
3. Deckel aufdrücken, bis die 8 Haken einrasten. Die Dome drücken die Platine auf die Säulen.

## Annahmen, bitte nachmessen
- Taster 4,3 mm hoch (`SW_H`), LED-Oberkante 8,7 mm über der Platine (`LED_H`). Die LED steckt 3 mm tief im Lichtrohr (`TUBE_OVERLAP`), bei höher eingelöteten LEDs passt es bis etwa 3 mm mehr.
- USB-B 10,9 mm hoch, Hohlstecker-Bohrung 6,35 mm über der Platine. Ausschnitte: USB 14,8 x 12,6 mm, Hohlstecker Ø 11 mm.

## ESP32-Antenne
Das Modul ragt etwa 5,9 mm über die obere Platinenkante. Die obere Wand hat dort einen 20 mm breiten Ausschnitt, die Antenne steht ca. 3 mm aus dem Gehäuse. Dort nichts anbringen.
