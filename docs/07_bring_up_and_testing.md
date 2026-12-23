**English** | [简体中文](07_bring_up_and_testing.zh-CN.md)

# 7. Bring-up and testing

Build and test one block at a time. Do **not** connect the telephone line
until step 7.2.6.

## 7.1 Tests on the PC (no hardware)

```
powershell -ExecutionPolicy Bypass -File tests\host\build.ps1
```

Expected output: `95 passed, 0 failed`. Set `LG_VERBOSE=1` to see the device
log in the simulated scenarios. The tests cover:

| Group | What is checked |
|---|---|
| Tones | Dial / ringback / busy / congestion for China, Germany, USA, UK (incl. the UK double ring); voice; line noise; a weak busy tone |
| DTMF | All 16 keys round trip; high tone 1-4 dB above low tone (ETSI); a 1 kHz beep is never a key; read-back fits |
| Keypad | Every command, errors, `**`, too long |
| Settings | Newest record wins, a torn (half-written) record is skipped, full sector, CRC-32 check value |
| Policy | Exit delay, 5-minute gap, daily limit, repeat, battery warning once a day, disarm |
| Video (analog camera) | A simulated camera signal (`cvbs_synth.c`): PAL and NTSC, sample clock ±1 %, weak signal + noise, clamp drift, strong colour, 20 different capture start times, a still scene must stay still, no signal |
| Vision | Walking person, cat, empty room, lamp, dark, each through the simulated PAL and NTSC camera; the one-frame darkness check |
| Scenarios | 14 whole-house stories, including "person and low battery in one wake-up stay two codes", "line busy between two calls of a code", "family on the phone for 10 minutes", "incoming call ringing", "someone lifts the phone during our call", "mobile switched off", "camera broken", "number typed on the house phone" |

## 7.2 On the bench, step by step

Tools: a multimeter, a USB-serial adapter (3.3 V) for the debug port (PA9,
115200 8N1), an ST-Link for SWD. A microamp meter or a multimeter on its µA
range helps for 7.3.

1. **Power only.** Insert the cell; measure 3V3 (3.25-3.35 V). Without the
   MCU board, the board should draw about 25 µA (LDO + PIR + charger + divider).
2. **MCU.** Flash `build\fw\lineguard_f429.hex`. The debug port prints
   `LineGuard wake, reason 1` (power-on), `battery mV ...`, then the camera
   self test. If the RTC prints `no 32.768 kHz crystal`, check the LSE.
3. **Inputs.**
   - Arm switch ON: the LED blinks 3 times and the log says
     `armed: exit delay started`.
   - Wave a hand in front of the PIR after 60 s: the log says
     `motion: checking with camera`.
   - Press SETUP: the log says `setup: lift the house phone handset`.
4. **Camera.**
   - First check the camera on a TV or a cheap "AV" monitor: is there a
     picture? If the TV shows nothing or rolling stripes, the camera may be in
     AHD/TVI/CVI mode; switch it to CVBS ([06_hardware.md](06_hardware.md) §6.5).
   - With power on, measure 12 V at J6 during a check, and about 0.6 V at Vb
     (D31 anode).
   - The log prints `camera: PAL, sync amplitude 300 mV (want ~300)` (or NTSC)
     when the picture is decoded. 250-350 mV is fine.
   - `camera: no video signal`: no signal on PA6. Check J4, R70, C40, the 12 V
     supply, and that the camera really sends CVBS.
   - `camera: no field sync` or `line syncs lost`: there is a signal but not
     a standard one, or it is very noisy. Check the clamp (D31, R73), the
     ground between camera and board, and the AHD/CVBS setting. A
     sync amplitude far below 300 mV means the signal is loaded twice (a
     second 75 Ω somewhere) or the camera is not terminated.
   - The log shows `vision: ...` with hits, area, width, height for each
     check.
5. **Setup loop, still without the line.**
   - Connect a house phone to PHONE and press SETUP. The boost makes 24 V
     (measure at R62).
   - Lift the handset: two beeps. Type `*7#`: three low beeps (no number
     yet). Type your number and `#`: a long beep and the read-back.
   - If keys are not recognised, measure the audio at PA1 (about 1.65 V DC
     with a few hundred mV of AC while you press a key).
6. **Line.** Only now plug LINE into the wall.
   - Lift the house phone: normal dial tone. Hang up.
   - Type `*8#` in setup mode and hang up. The log shows the dialer:
     `call ended: busy tone (app rejected)` (with the app), or `ringback heard`
     (without it).
   - Your phone shows the TEST notification.
7. **The "stay out of the way" rules on the real line.**
   - Start a test (`*8#`), then pick up the house phone during the device's
     call. The log must say `call stopped: house phone picked up` within a
     moment, and you must hear a dial tone.
   - Stay on the phone for a minute. The device must not take the line
     (`line in use: waiting`), and must call after you hang up.
   - Have someone call the home number just before a test. The device must
     not answer it.

## 7.3 Measuring the battery current

Put the meter (µA range) in series with the cell. Arm the device and wait
until the LED is off.

| Expected | Value |
|---|---|
| Standby, armed | 25-40 µA (budget ~29 µA, [06_hardware.md](06_hardware.md) §6.6) |
| Standby, disarmed | 10-25 µA |
| Short peaks every ~32 s | Watchdog wake-up, a few ms |

If it is much higher, check the core board's power LED and regulator, then
the camera rail (PB12 must be high in Standby: R31 pull-up), then the PIR.

## 7.4 Debug options

- `LG_DEBUG_LOWPOWER` (compile flag) keeps the SWD debugger connected in
  Stop/Standby. It costs current; use it only on the bench.
- Every decision the firmware makes is printed on the debug port in plain
  English.
