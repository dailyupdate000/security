**English** | [简体中文](11_pcb_altium.zh-CN.md)

# 11. PCB for Altium Designer 15

The circuit of [04](04_telephone_interface.md) and [06](06_hardware.md) as a
schematic and a placed circuit board, ready to import into Altium Designer 15.

![Board top view](../hardware/pcb/lineguard_board.svg)

![The finished device (drawing)](../hardware/pcb/lineguard_product.svg)

## 11.1 What is in `hardware/pcb`

| File | What it is |
|---|---|
| `lineguard.sch` | Schematic, EAGLE 6.4 XML. One sheet, one column per block (line entry, ring detector, line-idle sense, hook, setup loop, audio, relay drivers, MCU, power, boosts, camera, wake-up). Pins connect by net labels |
| `lineguard.brd` | Board, EAGLE 6.4 XML: 170 x 120 mm outline, all 129 parts placed, all 83 nets as connection lines (ratsnest). **Not routed** |
| `lineguard.net` | The same connections as a Protel netlist, to cross-check in Altium |
| `lineguard_board.svg` | Picture of the placed board (above) |
| `lineguard_product.svg` | Drawing of the finished device (above). An illustration, not a photo |
| `check_report.txt` | Result of the generator's checks |

All of these are made by `tools/pcb/gen_pcb.py` from one description of the
circuit (`tools/pcb/pcb_design.py`), the footprints (`tools/pcb/pcb_lib.py`)
and the pin numbers read from the datasheets (`tools/pcb/datasheet_pins.json`,
with page numbers). To change the board, change those files and run:

```
python tools\pcb\gen_pcb.py
```

It needs only Python 3.8 or newer, no other package, and works offline.

**Why EAGLE files?** Altium's own `.SchDoc` / `.PcbDoc` files are a closed
binary format. The Import Wizard of Altium Designer reads EAGLE 6.4 (or newer)
XML designs, a plain-text format with a public structure. This gives a real
schematic and board in Altium without hand-copying 350 connections.

## 11.2 Importing into Altium Designer 15

1. **File » Import Wizard » Next.** Choose **EAGLE Projects and Designs**.
2. Add `lineguard.sch` and `lineguard.brd` from `hardware/pcb`. Let the wizard
   create a new PCB project and an integrated library.
3. When it is done, the project has a SchDoc, a PcbDoc and the library with
   all symbols and footprints.
4. **Project » Compile PCB Project.** There should be no unconnected-pin
   errors except the pins marked as unused (`IO_n` on U1, the BAT54 `NC_PIN`,
   the open NC contacts of K1/K2, T1 key pins, RJ11 outer pins and pegs).
5. Cross-check: add `lineguard.net` to the project, then **Project » Show
   Differences**, comparing the netlist with the PcbDoc. There should be no
   differences.

Not tested in Altium Designer 15 itself (it is not installed here). The
generator checks the files for consistency (section 11.5), but if the wizard
in your version has no EAGLE entry or refuses a file, write down the message.
The EAGLE files also open in Autodesk EAGLE and in KiCad (free), which can
show whether the problem is the file or the importer.

## 11.3 Board overview

| Item | Value |
|---|---|
| Size | 170 x 120 mm, 2 layers, 4 x M3 holes in the corners |
| MCU | STM32F429VIT6 (LQFP-100) directly on the board, with its own decoupling, VCAP capacitors, BOOT0 resistor, NRST capacitor and 32.768 kHz crystal (DS9405 Table 19 p97, Figure 22 p92, p106, p121). No core board needed |
| Left part (brown in the picture) | **Telephone line side**: RJ11 sockets, PTC fuses, surge thyristor, bridges, holding circuit, ring detector, film capacitors |
| Dashed line at x = 58 mm | **Isolation line.** Only relays, optocouplers and the line transformer cross it: line pins on the left, low-voltage pins on the right |
| Right part | Low-voltage side: MCU, power, op-amp, boost modules, camera input, PIR, keys, SWD header |
| Top | 18650 holder |
| Right edge | Yellow RCA video input (J4), 12 V DC socket to the camera (J6) |
| Bottom edge | SWD/debug header (J5), SETUP key (S1), LED (D30), PIR (U9), arm-switch header (S2) |
| Modules | TP4056 charger and two MT3608 boost modules sit on pin headers (common module sizes; check yours) |

**Changes made for the board** (also in `hardware/bom.csv`):

- **K1 and K2 are now HK19F** (DPDT, both poles in parallel), like K3. On the
  smaller HK4100F the coil pins are only 2.54 mm from a contact pin
  (HK4100F spec p7), which leaves about 1 mm of copper gap. That cannot meet
  the 3 mm line clearance of [04](04_telephone_interface.md) §4.1. The HK19F
  has 7.62 mm between coil and contacts (HK19F spec p7) and 1000 VAC isolation
  (p.2).
- **R62 is now 1 W.** With the handset lifted in setup mode it carries about
  40 mA: 0.04² x 390 ≈ 0.62 W, too much for 1/2 W.
- **New parts for the MCU:** C50 (NRST), C51/C52 2.2 µF (VCAP), C53/C54
  (VDDA/VREF+), C55 4.7 µF and C70-C75 (one 100 nF per VDD pin), R80 (BOOT0),
  Y1 32.768 kHz CL 6 pF with C62/C63 6.8 pF. And C32, 100 nF at the op-amp.
- **Choices the docs left open:** C23 decouples the 1.65 V bias; C24 couples
  the DAC buffer to R55, so no DC flows into the transformer.

## 11.4 Before routing: rules to set in Altium

The generator gives three net classes: `LINE` (all nets that touch the
telephone line), `POWER` (battery, 3V3, 12 V, 24 V, IR LEDs) and the rest.

| Rule (Design » Rules) | Value |
|---|---|
| Clearance, `InNetClass('LINE')` to everything else | **3 mm** ([04](04_telephone_interface.md) §4.1). Between two LINE nets, 1 mm is enough |
| Width, `LINE` | 0.6 mm (loop current up to 60 mA, surge pulses) |
| Width, `POWER` | 0.8 mm (camera boost draws about 0.6 A from the cell) |
| Width, other | 0.25 mm |
| Polygon pour | GND on the bottom layer, **only right of the isolation line**. No copper pour on the line side |
| Keep-out | Nothing of the low-voltage side may be routed left of the dashed line, and no line net to the right of it. Exception: K3's NO contacts (setup loop, `SETUP_T` and `GND`) sit at the left end of K3. Route them straight back to the right, 3 mm from the line pads |

Routing hints:

- Route the line side first: J1 → F1/F2 → D1 → relay contacts, short and wide.
- Keep R74/C42/R75/C43 at PA6 (they are placed just below U1, pin 31). C43
  must be at the pin itself ([06](06_hardware.md) §6.5).
- Move C70-C75 next to their VDD pins (11, 19, 28, 50, 75, 100) and C51/C52
  to VCAP_1 (49) and VCAP_2 (73) when you route. Keep Y1 and C62/C63 within a
  few mm of pins 8 and 9, with GND around them.
- The camera's 12 V (J6) and the IR LEDs draw the most current: wide tracks
  from the boost module.

## 11.5 What was checked, and what was not

Checked by `gen_pcb.py` (results in `check_report.txt`) and by a separate
reader of the two XML files:

- every pin of every part has a pad, every net has at least 2 pads, no pad
  is in two nets;
- MCU pins and nets match `hardware/pin_map.csv` (the firmware's pin plan);
- the parts on the board match `hardware/bom.csv`;
- no two parts overlap, and all parts are on the board;
- **the smallest gap between line-side copper and low-voltage copper is
  3.18 mm** (K3, NC to NO contact pad). Requirement: 3 mm;
- every reference in the EAGLE files (parts, symbols, pins, packages, pads)
  resolves. Result: 129 parts, 83 nets, 350 connections, 0 errors.

Not checked:

- **Import into Altium Designer 15** itself (section 11.2).
- **Routing.** The board is placed, not routed. Placement is a first draft;
  expect to move parts while routing.
- Footprints marked "common" in `pcb_lib.py`: RJ11, RCA and DC sockets, the
  18650 holder, the TP4056 and MT3608 modules, the tactile switch. Their
  sizes differ between makers: **check every one against the part in your
  hand before ordering boards.**
- HK19F: the datasheet drawing does not say whether it is a bottom view. It
  is taken as one, as on the HK4100F sheet. A wrong guess means the relay
  does not fit (the pin pattern is not symmetric), so check with the part.
- TY-305P: the winding pins (2, 3, 6, 7) are placed from the drawing. The
  unused key pins (1, 4, 5, 8) get 2.8 mm holes because their exact offset is
  unclear in the drawing.
- See also [10_unconfirmed.md](10_unconfirmed.md) §10.5.
