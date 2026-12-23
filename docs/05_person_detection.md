**English** | [简体中文](05_person_detection.zh-CN.md)

# 5. Person detection

## 5.1 Two stages, for battery life

| Stage | Part | Current | On when |
|---|---|---|---|
| 1. "Something warm moved" | AM312 PIR sensor | 15 µA typ, 20 µA max (AM312 p.3) | always, while armed |
| 2. "Is it a person?" | Analog camera (12 V) + STM32F429 at 84 MHz | about 0.5-0.6 A from the cell for the camera and its 12 V boost, plus 20-43 mA for the MCU (DS9405) | about 4 s per PIR wake-up |

A camera that runs all the time would empty an 18650 cell in about 6 hours. The
PIR does the watching; the camera only gives a second opinion.

## 5.2 Capturing frames from an analog camera

The camera sends **composite video** (CVBS): one wire that carries the
picture brightness line by line, plus pulses that mark where each line and
each field begins (ITU-R BT.1700 and SMPTE 170M, `docs/standards`).

```
   one line (64 µs PAL, 63.6 µs NTSC)
   ─┐    ┌──~~──┐                                        ┌─  ← white (+0.7 V)
    │    │burst │   picture: higher = brighter           │
    │    │      └──────────────────────────────────────┘ │   ← blanking (0 V)
    └────┘                                               └─  ← sync tip (−0.3 V)
    4.7 µs sync
```

- The input circuit ([06_hardware.md](06_hardware.md) §6.5) holds the sync
  tips at about 0.4 V and filters out most of the colour signal.
- ADC1 samples PA6 1.615 million times a second (about 84 samples across
  the picture part of each line). DMA writes the samples into a 66 KB ring
  buffer.
- **Finding the field.** A low pulse longer than 15 µs can only be a
  field-sync pulse (line syncs are 4.7 µs, equalizing pulses 2.35 µs). The
  firmware waits for the first one after at least 1 ms without one; that is
  the start of a field. It then lets the DMA fill one more buffer length
  (20.5 ms, a whole PAL field) and stops.
- **Decoding** (`firmware/core/cvbs.c`):
  1. The sync-tip level is the lowest 2 % of the samples. A slicing level a
     little above it separates sync pulses from the picture.
  2. Each line sync is looked for where the previous one plus one line length
     predicts it. The line length is measured, so a sample clock that is 1 %
     off (the internal HSI oscillator) does not matter.
  3. The next field-sync pulse ends the field. Counting half-lines between
     the two tells **PAL (625) from NTSC (525)**; the firmware adapts by itself.
  4. For each line: the sync-tip level is the black reference, and the exact
     time of the sync edge is found to a fraction of a sample at its
     half-amplitude point. So every line is sampled at the same place, and a
     still scene gives the same picture every time.
  5. Brightness is scaled by the measured sync height (sync is 0.3 V, white is
     0.7 V above blanking), so a weak or strong camera signal gives the same
     grey values.
  6. 4 neighbouring lines are averaged into one output row. This also cancels
     most of what is left of the colour subcarrier, because its phase turns by
     180° (NTSC) or 270° (PAL) from one line to the next.
- Result: 80 x 60 grey pixels, 0 = black, 255 = white, the same format the
  person detector used before.
- The camera is switched on, then the firmware waits until it sends a usable
  picture (at most 3 s). 10 frames, 150 ms apart, are thrown away while the
  camera's automatic exposure settles. If the picture is dark halfway through,
  the infrared LEDs switch on. Then 6 frames are kept, about 0.15 s apart.

Tested on the PC with a simulated camera signal (`tests/host/cvbs_synth.c`):
PAL and NTSC, a sample clock 1 % fast or slow, a 60 % weak signal with noise,
clamp drift, strong colour, and captures starting at 20 different moments.
The average error is about 1 grey level out of 255 (about 3-4 in strongly
coloured areas). A still scene never looks like motion.

## 5.3 The algorithm (`firmware/core/vision.c`)

For each pair of consecutive frames (5 pairs):

1. **Difference.** `d = |new - old - (mean_new - mean_old)|`. Subtracting the
   change of the mean brightness stops the camera's own exposure changes
   from looking like motion.
2. **Threshold.** The noise level is the median difference (most pixels did
   not change). A pixel counts as "changed" if `d > max(14, 3 x median + 6)`.
3. **Light change.** If more than 60 % of the pixels changed, the cause is a
   lamp, the sun or a moved camera, not a person, and the pair is skipped.
4. **Clean-up.**
   - Keep a changed pixel only if at least 3 of its 3 x 3 neighbourhood
     changed, which removes isolated noise.
   - Then grow every pixel by one, which joins the edge fragments a moving
     body leaves.
5. **Largest region.** A flood fill finds the largest connected changed
   region and its bounding box.
6. **Shape test.** A person-like region:
   - covers 1.5 % to 55 % of the image;
   - is at least 12 rows tall (out of 60);
   - fills at least 22 % of its box;
   - is taller than wide (height ≥ 1.1 x width), or fills 80 % of the
     picture height (a person close to the camera).

If at least 2 of the 5 pairs contain a person-like region, the result is
**PERSON**.

The other results:

| Result | Cause | What the device does |
|---|---|---|
| **DARK** | Mean brightness below 10 even with IR | Trusts the PIR and alerts (`LG_DARK_ALERT = 1`) |
| **LIGHT_CHANGE** | Most pairs were light changes | No alert |
| **NO_PERSON** | Anything else | No alert |
| Camera fault | No answer, or frame timeout | Alerts (the PIR said "motion") |

## 5.4 What it can and cannot do

| Situation | Expected result |
|---|---|
| Adult walking through the view at 2-6 m | person (tested with a synthetic scene) |
| Cat or small dog walking on the floor | no person: too flat (tested) |
| Lamp switched on, sunlight through a window | light change or no person (tested) |
| Curtains moved by a heater | usually no person: the PIR may fire, the region is not person-shaped, but tall curtains can pass |
| Large dog standing on its hind legs, or a person crawling | can be wrong either way |
| A person standing perfectly still | the PIR does not fire, so nothing happens (true of every PIR system) |

This is a simple, explainable method that needs no training data. It runs in
a few milliseconds on the F429. Its limits are real; tune it for your room
(§5.5) or replace it (§5.6).

## 5.5 Tuning

All thresholds are in `firmware/core/lg_config.h` (`LG_VIS_*`).

To see what the device sees, use the debug serial port (115200 baud). After
each check the firmware prints the result, the number of hits, and the area,
width and height of the biggest region. Walk through the room, compare, and
adjust:

- `LG_VIS_AREA_MIN_PM` higher → ignores smaller things (pets, far away).
- `LG_VIS_MIN_HEIGHT` higher → needs taller regions.
- `LG_VIS_HITS_NEEDED` = 3 → fewer false alarms, may miss fast walkers.

## 5.6 Replacing the detector with a neural network (optional)

The F429 can run a small int8 person-detection network, such as the
96 x 96 grey "person detection" example of TensorFlow Lite for
Microcontrollers (about 250 KB of model in flash, roughly 100 KB of RAM). The
change is local:

- `vis_analyze()` keeps its signature;
- crop or scale one 80 x 60 frame to the network's input inside it;
- return `VIS_PERSON` when the score is above the threshold.

Memory: the 66 KB video ring buffer is free once a field is decoded, so it
can serve as the network's working memory.

This needs a one-time download of the library and model, which then go into
`firmware/third_party` like CMSIS. It is not included now because it cannot
be checked here without hardware, and the simple method already meets the
requirement.
