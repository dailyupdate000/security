**English** | [简体中文](06_hardware.zh-CN.md)

# 6. Hardware

Parts list with prices: [hardware/bom.csv](../hardware/bom.csv). Pins:
[hardware/pin_map.csv](../hardware/pin_map.csv) (same as
`firmware/port/stm32f4/board.h`). Telephone side in detail:
[04_telephone_interface.md](04_telephone_interface.md).

## 6.1 Block diagram

```
          USB 5 V (charging only)
               │
          ┌────┴─────┐  VBAT 3.0-4.2 V         ┌──────────┐ 3V3 (always on)
 18650 ───┤ TP4056 + ├──────────┬──────────────┤ HT7333   ├──────┬──────────┬───────────┬───────────┐
 cell     │ DW01A    │          │              │ LDO 3.5uA│      │          │           │           │
          └──────────┘          │              └──────────┘   STM32F429   relay coils  S2 arm switch  Q1 AO3401
                                │                              (Standby    K1 K2 K3     │             │ PERIPH_3V3
                          Q5 AO3401 (Q8 drives the gate)       3 uA)       (3.3 V)      PIR rail      ├─ MCP6002 op-amp
                                │                                                       ├─ AM312 PIR  └─ video clamp bias
                          MT3608 boost 24 V (setup only)                                ├─ PE2 sense
                                │                                                       └─ C31 -> WKUP pulse
                          R62 390 Ω -> K3 NO -> house phone
                                │
                          Q9 AO3401 (Q10 drives the gate) -> MT3608 boost 12 V -> J6 -> analog camera
          Q6 AO3400 -> IR LEDs (from VBAT, only while the camera looks)

 analog camera VIDEO (yellow RCA, J4) -> 75 Ω, clamp, 2 x RC -> PA6 (ADC1_IN6)
```

## 6.2 Power section

| Part | Detail | Source |
|---|---|---|
| Cell | 18650 Li-ion, e.g. Samsung INR18650-35E: 3350 mAh min, 3.6 V nominal, 2.65 V cut-off | Samsung spec p.3 |
| Charger | TP4056 module with DW01A + FS8205 protection. Draws < 2 µA from the cell when USB is unplugged (TP4056 p.2) and 3 µA for the DW01A | TP4056, DW01A datasheets |
| LDO | HT7333: 3.5 µA typ quiescent, 250 mA, 90 mV dropout at 40 mA | HT73xx p.4 |
| Relay coils | HK19F (all three relays; K1 and K2 use both poles in parallel) **3 V, 0.15 W (60 Ω)** version, powered from **3V3**. A full cell (4.2 V) is above the coils' 130 % limit (3.9 V). At 3.3 V each draws 55 mA | relay specs p.1 |
| PIR | AM312 runs from 2.7 to 3.3 V, absolute maximum 3.6 V, so it must use 3V3, never VBAT. It is powered through the arm switch | AM312 p.3 |
| PERIPH_3V3 | Q1 AO3401 high-side switch (gate pulled up by R31 to 3V3, so it is off in Standby). Feeds the op-amp and the video clamp bias | AO3401A p.2 |
| Boost | MT3608 module set to 24 V. Its input is switched by Q5 (AO3401). Q5's gate is pulled to VBAT by R40 and pulled down by Q8 (AO3400, gate = PD13). Driving Q5 directly from a 3.3 V pin would leave it half on at VBAT 4.2 V | MT3608 p.3 |
| Camera supply | A second MT3608 module (U11) set to **12 V**, switched the same way: Q9 (AO3401) from VBAT, gate pulled to VBAT by R76, pulled down by Q10 (AO3400, gate = PB14, R77 pull-down). The camera is completely unpowered except during a check. A typical cheap camera takes 100-150 mA at 12 V, about 0.5-0.6 A from the cell | MT3608 p.1-3 |

**The PCB** ([11_pcb_altium.md](11_pcb_altium.md)) carries the STM32F429VIT6
itself, with its crystal and capacitors, so it needs no core board. If you
build on perfboard with a core board instead:

**Modify the core board.**

- Remove its power LED, which can draw 1-3 mA, 100 times the whole
  Standby budget.
- Feed 3.3 V straight into its 3V3 pin and leave its own 5 V regulator
  (often an AMS1117, with mA of quiescent current) unpowered.
- The board must have the 32.768 kHz crystal (LSE). Without it the firmware
  falls back to the less accurate internal LSI and prints a warning.

## 6.3 Wake-up wiring (PA0 = WKUP)

```
 3V3 ──S1 (SETUP key)──┬── PC4 (R32 100k to GND)
                       └──|>|── D21 ──┐
 PIR out ───────────────┬─ PC2        │
                        └──|>|── D20 ─┤
 3V3 ──S2 (arm)── PIR rail ─┬─ AM312 VDD
                            ├─ PE2 (R65 1M to GND: 0 V when disarmed)
                            └─ C31 100n ──┬─|>|── D22 ─┤
                                          R66 100k     │
                                          GND          ├── PA0 / WKUP
                                                       R30 100k to GND
```

- The three BAT54 diodes form an OR gate into PA0. Any rising edge wakes the
  MCU from Standby.
- Switching the device on (arming) powers the PIR rail. C31 then sends a
  short pulse to PA0, so the MCU records the arming time (start of the exit
  delay).
- Switching it off just removes the PIR's power. No wake-up is needed, so no
  battery is spent.

## 6.4 Relay and switch drivers

| Driver | Gate pin | Pull resistor (holds it off in Standby) | Load |
|---|---|---|---|
| Q2 AO3400 | PD10 | R37 100 k to GND | K1 coil, 1N4148 flyback D10 |
| Q3 AO3400 | PD11 | R38 100 k to GND | K2 coil, D11 |
| Q4 AO3400 | PD12 | R39 100 k to GND | K3 coil, D12 |
| Q6 AO3400 | PB13 | R36 100 k to GND | 2 x TSHG6200 IR LED, each with 33 Ω from VBAT (~60 mA each) |
| Q8 AO3400 | PD13 | R35 100 k to GND | Q5 gate |
| Q10 AO3400 | PB14 | R77 100 k to GND | Q9 gate (12 V camera boost) |
| Q1 AO3401 | PB12 | R31 100 k to 3V3 | PERIPH_3V3 |

The AO3400 is fully on at a 2.5 V gate (48 mΩ max, p.2). In Standby all MCU
pins float, so the pull resistors decide. Every load is then off, and the
house phone stays on the line through K3's resting contacts.

## 6.5 Analog camera input

**Which camera.** Any cheap CCTV "board camera" or FPV camera with a
composite-video output (CVBS, the yellow RCA "AV" plug), PAL or NTSC (the
firmware finds out which). Most run from 12 V; many FPV cameras take 5-12 V.

- **Set it to CVBS.** Many recent "analog" CCTV cameras send AHD, TVI or CVI
  (high-definition analog) by default. The firmware cannot decode those. Buy a
  "CVBS only" (700-1200 TVL) camera, or switch the output to CVBS with the
  camera's menu cable or button (often: hold the button for 5 s).
- Black-and-white or colour both work. The firmware uses brightness only.
- A camera with its own IR LEDs makes D26/D27 unnecessary. It draws more
  current at night.

**The input circuit** (signal standard: `docs/standards/FACTS.md` §7):

```
 J4 (RCA) ──┬── C40 470n ──┬──────── R74 330 ──┬── R75 330 ──┬── PA6 (ADC1_IN6)
            │              │                   │             │
          R70 75 Ω      D31 BAT54 (K)        C42 560p      C43 560p
            │              │ (A)               │             │
           GND          Vb ≈ 0.6 V            GND           GND
                           │
                    R71 10k from PERIPH_3V3,
                    R72 2.2k + C41 1 µF to GND
                           R73 220k from the C40/D31 node to GND
```

| Part | Why |
|---|---|
| R70 75 Ω | The camera's output is made for a 75 Ω load; with it the signal is the standard 1 V p-p (sync 0.3 V, picture 0.7 V) |
| C40 + D31 + R73 | **Sync-tip clamp.** The coupling capacitor removes the camera's DC level. The diode stops the most negative part of the signal (the sync tips) at Vb − VF ≈ 0.6 − 0.2 = 0.4 V (BAT54 VF 0.22 V typ at 0.1 mA). R73 lets the level slide down slowly so the clamp acts on every line. The picture then sits at about 0.4-1.4 V, well inside the ADC range of 0 to 3.3 V |
| R71/R72/C41 | Makes Vb from PERIPH_3V3, so it is off in Standby |
| R74/C42, R75/C43 | **Two-section low-pass** (about 0.5 MHz). It keeps the picture detail an 80-pixel-wide image needs and weakens the colour subcarrier (3.58 / 4.43 MHz) about 20-30 times (each section: 1 / sqrt(1 + (f / 0.8 MHz)²)). Otherwise sampling at 1.6 MHz would fold it into the picture as stripes. C43 sits directly on the pin: each ADC sample (7 pF max) takes its charge from it |

**Sampling** (`hal_f429.c`, `video_field()`):

- ADC1 converts PA6 continuously: ADC clock 84 MHz / 4 = 21 MHz, 10 bits,
  3-cycle sampling, so 13 cycles per sample = 1.615 MS/s (RM0090 p.401;
  DS9405 Table 75 allows up to 36 MHz).
- DMA2 stream 0 copies the samples round and round into a 66 KB buffer
  (33,100 samples = one PAL field of 20 ms plus a margin).
- The CPU watches the samples arrive. When a field begins (a sync pulse
  longer than 15 µs), it lets the DMA write one more buffer length, then
  stops it. `core/cvbs.c` turns the field into the 80 x 60 grey picture.
- See [05_person_detection.md](05_person_detection.md) §5.2 for the decoding.

**Cable.** The camera can sit apart from the board, on an ordinary AV cable
(a few metres) or a CCTV cable with power and video together (much
longer). The PIR must look at the same area as the camera.

## 6.6 Power budget

### Standby (armed, waiting)

| Consumer | µA (typ) | Source |
|---|---|---|
| STM32F429 Standby, RTC on LSE | 3.1 (up to ~4.3 with the PDR note) | DS9405 Table 28 |
| Watchdog wake-ups (one ~2 ms boot every ~32 s, ~10 mA) | ~0.6 (estimate) | own estimate |
| HT7333 LDO | 3.5 | HT73xx p.4 |
| AM312 PIR | 15 | AM312 p.3 |
| TP4056 + DW01A from the cell | ~2.5 + 3 | TP4056 p.2, DW01A p.9 |
| Battery divider R33/R34 (2 x 2.2 MΩ) | ~0.9 | 4 V / 4.4 MΩ |
| **Total** | **≈ 29 µA ≈ 0.7 mAh per day** | |

When disarmed, the PIR is unpowered: about 14 µA.

### Events

| Event | Current x time | mAh |
|---|---|---|
| PIR wake-up with camera check (camera start ~1 s, 10 settling frames, 6 analysed frames; MCU at 84 MHz) | ~0.6 A x 4 s | ~0.7 |
| Entry delay (Stop mode) | 0.3 mA x 30 s | 0.003 |
| One alert call (6.5 s waiting in Stop, ~15 s off-hook: K1 55 mA + MCU 11 mA + opto ~5 mA) | | ~0.3 |
| Person alert, sent twice | | ~0.6 |
| Setup session (boost + K3 + phone, 2 min) | ~300 mA x 120 s | ~10 |

### Example

The house is armed 10 h a day, with 3 PIR wake-ups a day (people passing a
window, pets) and one real alert per month:

0.7 + 3 x 0.7 + 0.6 / 30 ≈ **3 mAh per day**

The camera checks are now the biggest part: an analog camera needs 12 V and
more power than a small digital camera module, but it is only on for about
4 s per wake-up. A busy spot with 20 PIR wake-ups a day would use about
15 mAh a day (about 7 months per charge). Place the PIR so it does not see
the street, heaters or the sun.

On paper, 3350 mAh lasts about 3 years. In practice Li-ion self-discharge
(a few % per month) and the cell's ageing set the limit, so **charge every
6-12 months**. The device sends "battery low" (code 3) below 3.45 V. These
numbers are estimates from datasheets; measure your board as described in
[07_bring_up_and_testing.md](07_bring_up_and_testing.md) §7.3.

## 6.7 Building it

- **PCB or perfboard.** Keep the line side (left of the relays, optocouplers
  and transformer) in its own area, with at least 3 mm of clearance to
  everything else, and mark it "LINE - HIGH VOLTAGE".
- **Parts that carry line voltage:**
  - C20 must be a film capacitor rated 400 V.
  - C22 must be a film capacitor rated 250 V or more.
  - R20 must be at least 1/2 W.
- **Case:** plastic, with a window for the PIR lens. The arm switch goes
  inside or underneath. The camera can be in its own housing next to it
  (or further away, see §6.5).
- **Video:** keep R74/C42/R75/C43 close to the PA6 pin, with a short ground
  return to the MCU board.
