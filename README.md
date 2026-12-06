# SYNCHRO

**System for Yielding Networked CHannel Rail Operation**

SYNCHRO is a web-controlled DCC command station and booster for model railways, built as a school project at AGS Basel (BÜP, autumn semester 2026) by Jonas Henz. A browser on a phone or laptop talks over WiFi to an ESP32, which generates the DCC signal. A booster board with optical isolation and electronic short-circuit protection drives the track.

The full write-up is in [`Docs/SYNCHRO_Final_Project_Documentation.docx`](Docs/SYNCHRO_Final_Project_Documentation.docx). A short demo video is in `Docs/Video/`.

## Status

| Part | Status |
|------|--------|
| Web app and ESP32 firmware | Implemented and running |
| SYNCHRO_Booster v3.0 | One board assembled and tested: drives a locomotive, short-circuit latch and galvanic isolation work (5 boards ordered) |
| SYNCHRO_Zentrale | Assembled and working; two wires fix the VCC and EN connection of the ESP32 module (revision 2 will correct the schematic) |
| SYNCHRO_Modul | Not built, outlook only |

Known limits: the booster latch also trips when the track is switched on with a decoder connected (harmless, SW1 resets it); no RailCom feedback; turnouts and signals in the web app only change the picture.

## How it works

```
Browser (web app)
   │  WebSocket, JSON, port 81
   ▼
SYNCHRO_Zentrale  ESP32-S3, DCC from a 1 MHz timer interrupt (IO4 = A, IO5 = B)
   │  2 × MC74VHCT541 buffer, up to 8 outputs, JST XH4 (+5V_Z, A, B, GND_Z)
   ▼
SYNCHRO_Booster   6N137 optocouplers → L6203 H-bridge → track (about 15 V)
                  shunt + LM393 + 74HC02 latch: overcurrent trip at 2.0 A, reset with SW1
   ▼
Locomotive decoder (tested with Döhler & Haass DH10C-3, address 3)
```

The control side and the power side share no ground. Only the optocouplers cross the isolation slot on the booster.

## Folder structure

| Folder | Content |
|--------|---------|
| `Docs/` | Final project documentation, requirements, cost calculation, order list, datasheets (`Docs/Datasheets/`), KiCad exports (`Docs/Grafiken_KiCad/`), demo video |
| `Hardware/SYNCHRO_Zentrale/` | KiCad project of the central unit, Gerber files |
| `Hardware/SYNCHRO_Booster/v3.0/` | KiCad project of the current booster, Gerber files, STEP model |
| `Hardware/Gehaeuse/` | 3D-printed enclosure (STEP, STL, generator script) |
| `Hardware/LTSpice/` | Simulation of the trip threshold and filter (`Booster_Sim_V1.3`) |
| `Hardware/Library/` | Symbols, footprints and 3D models used in the KiCad projects |
| `Software/SYNCHRO_Software/` | Web app and ESP32 firmware (`esp32/synchro_esp32/`), message protocol in `esp32/PROTOKOLL.md` |
| `Software/SYNCHRO_DCC_Testsoftware_v1.0/` | PlatformIO test program for the locomotive ramp test |
| `archiv/` | Superseded versions, backups and working files, with the original folder structure |

## Getting started

1. Open `Software/SYNCHRO_Software/esp32/synchro_esp32/synchro_esp32.ino` in the Arduino IDE (board package `esp32` core 3.x, libraries WebSockets and ArduinoJson 7) and upload it. The ESP32 opens the WiFi `SYNCHRO` at `192.168.4.1`. Details are in `Software/SYNCHRO_Software/esp32/README.md`.
2. Join that WiFi, start `Software/SYNCHRO_Software/start_localhost.bat` and enter the IP address in the top bar of the web app.
3. Connect the Zentrale to a booster with the XH4 cable, power the booster with 15 V and press "Gleis ein".

## Hardware notes

- All boards are designed in KiCad. `*.kicad_pro`, `*.kicad_sch` and `*.kicad_pcb` are versioned. Backups (`-backups/`, `*.bak`), local state (`*.kicad_prl`) and `.history/` are ignored through `.gitignore`.
- The Zentrale needs 12 V at J10. The booster needs an external supply (Mean Well LRS-150-15, 15 V, 10 A is used).
- The ESP32 must never be connected directly to the track.

## Tools

`git_universal_manager.ps1` and `Start_Universal_Git_Manager.bat` are a small helper for Git operations on this repository.

## License

See [`LICENSE`](LICENSE) for the license of the software and [`LICENSE-HARDWARE-DOCS`](LICENSE-HARDWARE-DOCS) for the hardware design files and the documentation.

© 2026 Jonas Henz
