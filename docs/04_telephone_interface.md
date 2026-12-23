**English** | [简体中文](04_telephone_interface.zh-CN.md)

# 4. The telephone line interface

This is the part of the project that touches the public telephone network.
It is built from cheap discrete parts instead of a DAA chip (a "data access
arrangement" chip, as used in modems). Every value below comes from a
document in `docs/datasheets` or `docs/standards`; `FACTS.md` in those
folders gives the page numbers.

## 4.1 Safety and law first

- An idle line carries **40-60 V DC**. Ringing adds **up to ~90 V rms AC**
  (ETSI ES 203 021-3 tests ring detection at 90 V rms). Lightning and
  power-line faults can induce hundreds of volts. Never touch the line side
  while it is plugged in.
- Everything on the line side is separated from the battery and the MCU by
  three kinds of isolation:
  - relays: 1000 VAC coil to contact (HK19F spec p.2);
  - optocouplers: 5 kV rms (PC817 p.4, PC814 p.5);
  - the line transformer: 1500 VAC (TY-305P p.1).
  Keep at least 3 mm between line-side copper and everything else on the
  board.
- Many countries require type approval (China: 进网许可) for equipment
  *sold* for the public network. This is a personal, home-built device. The
  design follows the European attachment standard ETSI ES 203 021 (saved in
  `docs/standards`) as a technical guide, but it has **not** been tested or
  approved by anyone.

## 4.2 How an analog line works (in 6 facts)

1. **On-hook:** the exchange feeds 40-60 V DC through about 2 x 200-400 Ω.
   No current flows while every phone is on-hook. ETSI allows a device at most
   the leakage of a 4 MΩ resistor: 12.5 µA at 50 V (ES 203 021-3 §4.4.1).
2. **Off-hook:** a phone that wants the line draws 20-50 mA. The line
   voltage then falls to roughly 6-12 V. ETSI gives an upper limit for this
   voltage: 9 V at 20 mA, 14.5 V at 42 mA, 40 V at 50 mA (ES 203 021-3
   Table 5).
3. **Ringing:** the exchange sends ~25 Hz AC on top of the DC, 1 s on / 4 s
   off in China. A ring detector must present at least 16 kΩ at 25/50 Hz and
   draw less than 0.6 mA DC during ringing (ES 203 021-3 §4.4.2).
4. **Dial tone, ringback, busy:** these are audio tones from the exchange.
   China uses 450 Hz for all three: continuous = dial tone; 1 s on, 4 s off =
   ringback; 0.35 s on, 0.35 s off = busy (ITU-T OB 955 annex, p.8). Other
   countries: see §4.6.
5. **DTMF dialling:** each key is a pair of tones: one of
   697/770/852/941 Hz plus one of 1209/1336/1477/1633 Hz (ITU-T Q.23). ETSI
   asks for tones of at least 65 ms and pauses of at least 65 ms. The high
   tone should be at -9 dBV and 1-4 dB louder than the low tone
   (ES 203 021-3).
6. **Audio impedance:** about 600 Ω, so a 600:600 transformer matches it.

## 4.3 The circuit, block by block

```
 LINE (wall)                                                   PHONE (house phone)
  J1 tip ──F1 PTC──┬────────────────────────────────── K3 NC ── J2 tip
  J1 ring ─F2 PTC──┼──┬─────────────────────────────── K3 NC ── J2 ring
                   │  │                                    (K3 NO -> local 24 V loop, setup mode)
                  D1  │  P3100SB surge thyristor across the line
                   │  │
   ┌───────────────┼──┼───────────── (A) ring detector: C20 0.47u/400V + R20 22k
   │               │  │                  + D23/D24 12 V zeners back to back + U8 PC814
   │               │  │
   │      K2 NO ───┤  ├─ (B) line-idle sense (only while K2 is closed, 60 ms):
   │               │  │      BR2 MB6S -> D25 27 V zener -> R21 100k -> U6 PC817 LED
   │               │  │
   │      K1 NO ───┘  └─ (C) hook: H+ / H-
   │                         ├─ BR1 MB6S -> holding circuit (gyrator) Q7 MJE340
   │                         │     with R52 100 Ω, and U7 PC817 + R43 680 Ω across R52
   │                         └─ C22 1u/250V -> T1 600:600 primary
   │
   └─ everything right of here is isolated: optocoupler outputs, relay coils, T1 secondary
```

### (A) Ring detector: draws no DC, works on both polarities

`C20 (0.47 µF / 400 V) -> R20 (22 kΩ) -> D23/D24 (two 12 V zeners in
series, back to back) -> U8 PC814 (AC-input optocoupler)`, across the line.

- C20 blocks DC completely, so the on-hook leakage is zero.
- At 25 Hz, C20 has 1/(2π·25·0.47 µF) = 13.5 kΩ. Together with R20 the
  impedance is about 26 kΩ, above ETSI's 16 kΩ minimum.
- At 75 V rms ringing, about 2.4 mA rms flows. The PC814 (CTR at least 20 %
  at 1 mA, p.6) then gives at least 0.5 mA. Into R41 (100 kΩ) that drives PC3
  fully high.
- The zeners ignore anything below about ±13 V, so caller-ID data, speech
  and the click of a phone being lifted do not count as rings.
- The output also drives EXTI3, so a ring ends a Stop-mode sleep early.

### (B) Line-idle sense: zero current when the line is in use

`K2 (normally open) -> BR2 bridge -> D25 27 V zener -> R21 100 kΩ -> U6
PC817 LED`. K2 is closed for **60 ms** only, right before the device goes
off-hook.

| Line state | Line voltage | Current through the sense path | U6 | PC0 |
|---|---|---|---|---|
| Idle | ~48 V | (48 - 1.4 - 27 - 1.2) / 100 k ≈ **0.18 mA** | on | low = idle |
| House phone in use | ~6-12 V | **0** (below the zener) | off | high (R42 220 k pull-up) |
| K2 open (normal) | any | 0 | off | high |

The 0.18 mA for 60 ms is above ETSI's on-hook leakage limit (12.5 µA). That
limit is meant for a permanent load, and the sense path is connected only for
60 ms before each alert call, but strictly the device does not meet it during
that check. A lower current needs an optocoupler with a higher gain at low
current; see [10_unconfirmed.md](10_unconfirmed.md).

If your line idles below ~32 V (some fibre modems), use a lower zener
(BZX55C18) for D25.

### (C) Hook switch, holding circuit and audio

When K1 closes, two branches are connected to the line:

**DC branch: the holding circuit (an "electronic inductor", or gyrator).**
After BR1, transistor Q7 (MJE340, 300 V) is wired as follows:

- R47 = R48 = 100 kΩ divide the line voltage in half;
- C21 (4.7 µF) smooths that half-voltage, so it follows only slow changes;
- the emitter resistor R52 = 100 Ω sets the current.

The DC current is (V/2 - 0.7 V) / 100 Ω. Seen from the line this is roughly
a 200 Ω resistor plus 2.8 V of diode and transistor drops:

| Current | Our voltage | ETSI maximum (ES 203 021-3 Table 5) |
|---|---|---|
| 0 mA | 2.8 V | 9.0 V |
| 20 mA | 6.8 V | 9.0 V |
| 42 mA | 11.2 V | 14.5 V |
| 50 mA | 12.8 V | 40 V |

For audio, C21 holds the base still, so the transistor behaves like a
constant-current sink. It barely loads the 600 Ω audio path. Q7 dissipates
about 0.2 W, which needs no heatsink.

**Loop-current sense.** U7 (PC817) LED with R43 = 680 Ω sits across R52. At
46 mA the voltage across R52 is 4.6 V, giving about 5 mA in the LED. If a
house phone is lifted, our share of the current drops to about half: 2.3 V
across R52, about 1.8 mA in the LED. The output (collector to 3.3 V, emitter
to R44 = 100 Ω and ADC PA3) shows a clear drop. The firmware compares it
with the value measured 0.6 s after going off-hook. Below 70 % means "a house
phone was lifted", and the device hangs up at once.

**AC branch: the line transformer.** C22 (1 µF / 250 V film) in series with
T1 (600:600, e.g. Triad TY-305P) is the audio path. On the isolated side:

- T1's secondary has one end on a 1.65 V bias (R53/R54) and the other end on
  node AUD.
- **Send:** DAC_OUT2 (PA5) feeds U5A (MCP6002, unity-gain buffer, because the
  DAC needs at least 5 kΩ of load: DS9405 Table 86), then R55 = 300 Ω, then
  AUD.
- **Receive:** U5B, an inverting amplifier with a gain of about 4
  (R56 10 kΩ in, R57 39 kΩ feedback), takes AUD and feeds ADC PA1.
- In setup mode the local loop (the house phone) also feeds U5B through
  C26 + R59 (22 kΩ), and the beeps reach the handset through C25 + R58 (1 kΩ).

**Send level.** One DTMF tone of 0.77 V peak at the buffer gives about
0.77 × 600/(300+600) ≈ 0.51 V peak on the line, minus 1.5 dB of transformer
loss: about 0.43 V peak, 0.30 V rms, which is -10.4 dBV. The firmware uses
950 counts (0.77 V) for the high tone and 79 % of that for the low tone
(2 dB lower), close to the ETSI nominal -9 / -11 dBV. Fine-tune with R55 on
real hardware (lower R55 = louder).

### (D) Protection

- **F1, F2 Littelfuse TRF250-120:** hold 0.12 A, trip 0.24 A, 250 V rms
  fault rating. They open on power-cross faults and reset themselves.
- **D1 P3100SB:** a thyristor surge protector. It stands off 275 V, so it
  never fires on ringing (90 V rms ≈ 127 V peak plus 60 V DC = 187 V). It
  switches on at 350 V and holds a short until the surge is over (holding
  current at least 150 mA, so the exchange's own current cannot keep it on).
- **BR1, BR2 MB6S:** 600 V, so the circuits work with either line polarity
  (lines reverse polarity during some calls).

## 4.4 The setup loop: typing the mobile number on the house phone

In setup mode, K3 (DPDT, normally closed) moves the house phone from the
line to a local loop:

`MT3608 boost (24 V) -> R62 390 Ω (1 W) -> phone -> GND`

An off-hook phone then draws (24 - ~8) / 390 ≈ 40 mA, which is enough for
any phone's keypad. R62 then dissipates 0.04² x 390 ≈ 0.62 W, so it must be a 1 W resistor. The divider R63/R64 (100 k / 10 k) lets ADC PC1 see
"handset lifted" (loop voltage below about 15 V).

The line is not connected to the house phone during setup, so the exchange
never hears the digits: nothing is dialled by mistake, and no call is made.

## 4.5 What the firmware listens for

The firmware analyses 25 ms blocks of 200 samples at 8 kHz:

- **Tone purity**, from Goertzel filters (one DFT bin each) at 350, 400,
  425, 440, 450, 480 and 620 Hz, grouped as in the national tone plans. The
  purity is the share of the block's energy inside the best group:
  1.0 for a pure tone, below 0.3 for speech.
- **Cadence:**
  - continuous tone of 0.8 s or more = dial tone;
  - two cycles of at most 0.9 s on and 0.9 s off = busy or congestion;
  - a tone burst of at least 0.3 s followed by 1.8 s or more of silence =
    ringback.
- **Voice:** 4 of the last 8 blocks have energy but low purity.
- **DTMF in setup mode:** 205-sample blocks at the 8 frequencies, with twist
  limits of -8 to +4 dB and a second-tone rejection, held for 2 blocks.

## 4.6 Country notes (from ITU-T Operational Bulletin 955 annex)

| Country | Dial | Ringback | Busy | Works with the default rules? |
|---|---|---|---|---|
| China | 450 continuous | 450, 1.0 / 4.0 | 450, 0.35 / 0.35 | yes (tested) |
| Germany | 425 continuous | 425, 1.0 / 4.0 | 425, 0.48 / 0.48 | yes (tested) |
| United States | 350+440 | 440+480, 2.0 / 4.0 | 480+620, 0.5 / 0.5 | yes (tested) |
| United Kingdom | 350+440 | 400+450, 0.4-0.2-0.4 / 2.0 | 400, 0.375 / 0.375 | yes (tested) |
| Japan, India (long distance) | - | off time exactly 2.0 s | - | yes (rule is "off ≥ 1.8 s") |
| Egypt, Georgia, Iraq, Sudan, ... | - | - | busy on-time 1.0 s | **no**: busy looks like ringback. The call still ends after 2 "ringbacks" or 25 s |

The device does not need to know the country: all groups are checked at
once.
