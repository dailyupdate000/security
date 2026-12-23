**English** | [简体中文](README.zh-CN.md)

# LineGuard: a wired, battery-powered home security camera that alerts your phone over the telephone line

LineGuard is a small STM32F429 device. It sits on your home telephone line,
runs on its own battery and watches a room. When its camera sees a person,
it **calls your mobile phone over the landline**. The LineGuard Android app
recognises the home number, **rejects the call silently** (your phone does
not ring) and shows an alarm notification. The number of calls in a row is
the message, the "code":

| Calls in a row | Meaning |
|---|---|
| 1 | Person detected (alarm sound on the phone) |
| 2 | Test (you asked for it with `*8#`) |
| 3 | Device battery low |
| 4 | Device fault (no video signal from the camera) |

No radio, no Wi-Fi, no Bluetooth, no GSM module, no internet, no cloud,
no monthly fee. A call that is rejected and never answered is normally
free; check this with your telephone company.

## What the project guarantees, and how

| Requirement | How LineGuard meets it | Where |
|---|---|---|
| Connected to the home telephone line | Plugs in between the wall socket and the house phone (2 x RJ11) | [docs/06_hardware.md](docs/06_hardware.md) |
| Own battery, minimum use | One 18650 cell. The device sleeps in Standby (~3 µA MCU, ~30 µA in total) and is woken by a 15 µA PIR sensor. The camera only switches on to check a motion. Several months to a year per charge, depending on how often the PIR fires (about 0.7 mAh per camera check); this must be measured | [docs/06_hardware.md §6](docs/06_hardware.md#66-power-budget) |
| Camera detects a person | Cheap analog camera (CVBS / "AV" output, PAL or NTSC) sampled by the STM32 ADC; person check on the STM32 (frame difference + shape) | [docs/05_person_detection.md](docs/05_person_detection.md), [docs/06_hardware.md §6.5](docs/06_hardware.md#65-analog-camera-input) |
| Alert reaches the Android phone | Calls the mobile; the app reads the caller ID and the number of calls | [docs/01_system_overview.md](docs/01_system_overview.md) |
| Does not affect the house telephone | Never takes the line while it rings or while anyone uses it; leaves at once if someone lifts a phone; a dead device leaves the phone connected | [docs/02_how_it_stays_out_of_the_way.md](docs/02_how_it_stays_out_of_the_way.md) |
| Does not disturb the mobile user | The app rejects the device's calls before they ring; one notification per event | [docs/02_how_it_stays_out_of_the_way.md](docs/02_how_it_stays_out_of_the_way.md) |
| Phone number entered in the app / on the house telephone | Home number typed in the app; mobile number typed on the house phone's keypad in setup mode | [docs/03_user_guide.md](docs/03_user_guide.md) |
| Minimal budget | About ¥115-190 in parts, including a 2-layer PCB (estimate) | [hardware/bom.csv](hardware/bom.csv) |
| No wireless device | Only wires: phone line, USB charging cable | - |
| Offline development | Firmware and app build with no internet after a one-time download; every datasheet and standard is in the project as a real PDF | [docs/08_build_offline.md](docs/08_build_offline.md) |

## Folder map

| Folder | Contents |
|---|---|
| `firmware/core` | Portable logic, tested on the PC: tone and DTMF detection, dialer, person detection, keypad, settings, alarm policy |
| `firmware/app` | What happens on each wake-up (`app.c`), `main.c` |
| `firmware/port/stm32f4` | STM32F429 drivers built on ST's HAL library, video capture (ADC1 + DMA), HAL configuration, startup, linker script |
| `firmware/third_party/cmsis` | ARM CMSIS and ST device headers (Apache-2.0 / BSD) |
| `firmware/third_party/stm32f4xx_hal_driver` | ST's STM32F4 HAL library v1.8.6, only the modules the firmware uses (BSD-3-Clause) |
| `tests/host` | PC tests with a simulated house, exchange, mobile phone and analog camera (PAL / NTSC video signal) |
| `tests/target` | Firmware build with zig (no Keil needed) |
| `android` | Android app (Java, no libraries) and `build_offline.ps1` |
| `hardware` | `pin_map.csv`, `bom.csv` |
| `hardware/pcb` | Schematic and placed board for Altium Designer 15 (EAGLE XML import), netlist, board picture, product drawing: [docs/11_pcb_altium.md](docs/11_pcb_altium.md) |
| `docs` | Guides (each in English and Chinese) |
| `docs/datasheets` | 26 datasheets / manuals as PDF, `FACTS.md` with page numbers |
| `docs/standards` | ITU-T and ETSI telephone standards, ITU-R BT.1700 / SMPTE 170M video standards (PDF), Android reference pages (HTML + text) |
| `tools` | Helper scripts (offline kit, ELF size, PCB generator `tools/pcb`) |

## Quick start

1. Read [docs/01_system_overview.md](docs/01_system_overview.md) and [docs/02_how_it_stays_out_of_the_way.md](docs/02_how_it_stays_out_of_the_way.md).
2. Once, while online: `tools\offline\fetch_offline_kit.ps1` (Python wheels, Keil packs, JDK and Android build tools). After that everything works offline.
3. PC tests: `powershell -ExecutionPolicy Bypass -File tests\host\build.ps1` (expected: `95 passed, 0 failed`).
4. Firmware: `powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1`, then flash `build\fw\lineguard_f429.hex` with ST-Link, or use Keil ([docs/08_build_offline.md](docs/08_build_offline.md)).
5. App: `android\build_offline.ps1 -Jdk ... -BuildTools ... -Platform ...` and install `android\build\lineguard.apk`.
6. Build and bring up the hardware block by block: [docs/07_bring_up_and_testing.md](docs/07_bring_up_and_testing.md).
7. Daily use: [docs/03_user_guide.md](docs/03_user_guide.md).

## Status (2026-12-22): be honest about what is proven

| Item | Status |
|---|---|
| PC tests (tones in CN/DE/US/UK cadences, DTMF, dialer rules, analog video decoding PAL/NTSC, vision, keypad, settings, policy, 14 whole-house scenarios) | **95 / 95 pass** |
| Firmware build for STM32F429 (zig/clang, `-Wall -Wextra -Werror`) | **Builds**: 36 KB flash (with the ST HAL), 139 KB RAM (66 KB of it is the video buffer) |
| Android app build (offline script, JDK 17, build-tools 34) and its decoder test | **Builds, 15 / 15 pass** |
| Firmware on real hardware | **Not yet run.** Never flashed on a board |
| Hardware | **Not yet built.** Values are from the datasheets; see [docs/10_unconfirmed.md](docs/10_unconfirmed.md) |
| PCB | Schematic and board generated and checked (0 problems, 3.18 mm smallest line clearance); **not routed, not yet opened in Altium** ([docs/11_pcb_altium.md](docs/11_pcb_altium.md)) |
| App on a real phone | **Not yet installed on a phone** |

Everything that is not proven yet is listed, with a way to check it, in
[docs/10_unconfirmed.md](docs/10_unconfirmed.md).

## Safety and law

A telephone line carries up to ~60 V DC and ~90 V AC ringing, and can carry
lightning surges. Every part touching the line is isolated from the
electronics (relays, optocouplers, a 1500 V transformer) and protected (PTC
fuses, a surge thyristor). Do not work on the line side while the line is
plugged in. Rules for connecting home-made equipment to the public telephone
network differ between countries; this is a personal project, not an
approved product. Read [docs/04_telephone_interface.md](docs/04_telephone_interface.md) §1.
