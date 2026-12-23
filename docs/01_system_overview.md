**English** | [简体中文](01_system_overview.zh-CN.md)

# 1. System overview: why it is built this way

## 1.1 The requirements

The owner asked for a home security device that:

1. is connected to the home telephone line;
2. has its own battery and uses as little of it as possible;
3. has a camera, and when the camera sees a person, sends a code (or does
   some agreed action) so that the owner learns about it on an **Android
   phone**, with an app;
4. does not affect normal use of the house telephone or of the owner's mobile
   phone, and does not disturb the mobile user;
5. lets the owner type the home number in the app and the mobile number on
   the house telephone;
6. costs as little as possible;
7. uses **no wireless device** at all;
8. comes with rich explanations in English and Chinese, can be developed
   offline, and ships real documents instead of web links.

The STM32F429 is a fixed choice.

## 1.2 The one hard question: how does a wired box reach a mobile phone?

The phone is somewhere outside. Without radio, the only path the box has to
the outside world is the telephone line. These ways to use it were compared:

| Way | What the box needs | What the phone needs | Cost | Verdict |
|---|---|---|---|---|
| **A. Call the mobile; the code is the number of calls** | Line interface + DTMF dialler (built from cheap parts, DAC makes the tones) | Caller ID of the home number; app with call-screening role (Android 10+) | Unanswered calls are normally free | **Chosen** |
| B. Call the mobile and play a voice / tone message | Same as A | The user must answer the call | Each alert is a charged call; disturbs the user | Rejected (disturbs; Android apps cannot hear call audio) |
| C. Fixed-line SMS | A fixed-line SMS service and an FSK modem | Nothing | Monthly fee; only some operators offer it | Rejected (not universal) |
| D. Dial-up modem to the internet + push service | Modem chip, an ISP dial-up account, a server | Internet + push service | Fees, server, complex | Rejected |
| E. Ethernet to the home router | Ethernet PHY (wired) + internet + a server | Mobile data | Router must be on; server | Not chosen; could be a later option (still wired) |

Way A needs nothing the owner does not already have, has no running cost
and no server, and works with any analog line (including the phone port of
a fibre modem / ONT, 光猫). Its limits are stated openly:

- It carries only a few codes, not photos. (Photos could be kept on a
  microSD card in a later version.)
- It is one-way. The device cannot learn for sure that the app received the
  alert, so it sends each person alert twice (3 minutes apart); the app
  shows the second one as a "repeat".
- The home line must send caller ID (主叫号码显示), and the mobile must not
  forward the call to voicemail when it is rejected.
- In a mains power cut it works only if the line itself still works. An old
  copper line is powered from the exchange and keeps working. A fibre modem
  (光猫) needs mains power, so its phone port goes dead in a power cut and the
  device cannot call, even though its own battery is fine. Put the fibre
  modem on a small UPS (see [03_user_guide.md](03_user_guide.md) §3.1).

## 1.3 The chain of events

```
  person enters the room
        |
        v
  PIR sensor (15 uA, always on while armed) ---- output high -----+
                                                                   | WKUP pin
  STM32F429 in Standby (~3 uA) <-----------------------------------+
        |  wakes in a few ms, on the 16 MHz internal clock
        v
  armed? exit delay over? not too soon after the last alert?
        | yes
        v
  84 MHz, analog camera on (~4 s): wait for a picture, 10 frames to settle, 6 analysed
  frame difference -> clean-up -> largest moving region -> person-sized and
  taller than wide in >= 2 frame pairs?
        | yes (or too dark / camera broken: trust the PIR)
        v
  entry delay 30 s (owner may switch the device off)
        |
        v
  DIALER: wait until nobody uses the line and it has not rung for 6.5 s
          -> off-hook -> dial tone -> DTMF digits of the mobile number
          -> hang up on busy / voice / ringback / 25 s
        |
        v                                       mobile phone
  telephone network  ----------------------->  Android asks the LineGuard app
                                                "allow this call?" BEFORE ringing
                                                app: caller = home number
                                                -> reject silently
                                                -> notification "PERSON DETECTED"
        |
        v
  back to Standby. 3 minutes later: same code once more (the app shows "repeat").
```

## 1.4 Main parts

| Block | Part | Why this part |
|---|---|---|
| Controller | STM32F429 | Required. Has a fast ADC with DMA that can sample composite video, a DAC to make DTMF tones, ADCs to hear the line, an RTC with backup registers that keep state in Standby, and a 3 µA Standby mode |
| Motion trigger | AM312 PIR | 15 µA typical, runs from 2.7 to 3.3 V. Lets the camera stay off almost all the time |
| Camera | Any cheap analog CCTV / FPV camera with a CVBS ("AV") output, PAL or NTSC, powered by a 12 V boost only while it looks | The cheapest cameras there are, wired, and the camera can sit away from the board. One ADC pin samples the video; the firmware decodes it to 80 x 60 grey pixels, enough to tell a person from a cat |
| Line interface | 3 relays, 3 optocouplers, a 600:600 transformer, a 300 V transistor, PTC fuses, a surge thyristor | Cheap discrete parts. Everything that touches the line is isolated from the electronics |
| Power | 18650 Li-ion cell, TP4056 charger module, HT7333 LDO | 3.5 µA LDO; charging by any USB cable |
| Setup feed | MT3608 boost to 24 V | Powers the house phone while you type the mobile number on it |
| Camera supply | MT3608 boost to 12 V | Powers the camera, only during a check |

## 1.5 How the firmware is organised

```
firmware/
  core/      no hardware access, tested on the PC
    tones.c      Goertzel filters: dial tone, ringback, busy, voice, DTMF keys
    tonegen.c    DTMF and beep synthesis (phase accumulator + sine table)
    dialer.c     the call state machine and every "do not disturb" rule
    cvbs.c       composite video samples -> 80 x 60 grey picture (PAL / NTSC)
    vision.c     person check on 80 x 60 grey frames
    keypad.c     commands typed on the house phone
    settings.c   phone numbers stored as CRC-checked records in flash
    policy.c     arming, delays, rate limits, battery warnings, repeats
  app/       app.c: one wake-up from start to sleep; main.c
  hal/       hal.h: the only interface to the hardware
  port/stm32f4/  hal_f429.c (clocks, RTC, Standby, ADC/DAC, relays, flash,
                 video capture with ADC1 + DMA), written with ST's HAL
                 library; stm32f4xx_hal_conf.h, startup, linker script
```

`tests/host/fake_hal.c` implements `hal.h` with a simulated house: a
telephone exchange that decodes the device's DTMF digits, house phones that
are lifted at given times, incoming rings, a mobile phone that rejects,
rings, answers or is switched off, and an analog camera that sends a simulated
PAL or NTSC video signal of a scene (`tests/host/cvbs_synth.c`). The scenario tests
check that the safety rules are never broken: for example, "never off-hook
while a house phone is in use" is counted as a violation by the simulator
itself, not by the code under test.

## 1.6 What runs on the phone

The Android app is small and has no internet permission:

- `HomeCallScreeningService`: Android calls it **before** an incoming call
  rings. If the caller ID matches the home number, it answers "reject, skip
  notification" within the required 5 seconds, then counts the call. A home
  call within 25 s of the previous one is a person at home calling again: it
  rings normally (the redial rule, [02](02_how_it_stays_out_of_the_way.md) §2.2).
- `BurstDecoder`: groups calls into bursts (a burst ends after 120 s without
  a call) and turns the count into a code. It also recognises the repeat and
  applies the redial rule.
- `Notifier`: an alarm notification for "person", a normal one for the
  others.
- `MainActivity`: home number, permission buttons, history.

Details: [09_android_app.md](09_android_app.md).
