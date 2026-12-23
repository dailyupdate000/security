**English** | [简体中文](03_user_guide.zh-CN.md)

# 3. User guide

## 3.1 Before you start: check your telephone services

| Check | Why | How |
|---|---|---|
| The home line is analog (a normal phone works on it), or it is the phone port of a fibre modem (光猫 "TEL"/"PHONE" port) | The device speaks analog telephone signals | Plug in a normal phone: you hear a dial tone |
| The home line sends caller ID (主叫号码显示) | The app recognises the device by the home number; hidden numbers never reach the app | Call your mobile from the home phone: the mobile must show the home number |
| The mobile does not forward rejected/busy calls to voicemail | Otherwise every alert becomes an answered (charged) call | Ask your operator or switch off "call forwarding when busy" (遇忙转移) |
| Your operator does not charge unanswered calls | The device's calls are rejected before anyone answers | Ask your operator |
| The phone line still works in a mains power cut | A fibre modem (光猫) needs mains power. In a power cut its phone port goes dead and the device cannot call, although its own battery is fine. An old copper line is powered from the exchange and keeps working | Switch off the mains to the fibre modem (or unplug its power) and lift a normal phone. No dial tone: put the modem on a small UPS (a 12 V mini-UPS for routers is enough; check the modem's power plug voltage) |
| The mobile runs Android 10 or newer | The call-screening role exists since Android 10 | Settings > About phone |

## 3.2 Installing the device

1. Charge the 18650 cell through the USB socket (any 5 V phone charger). The
   TP4056 module's LED shows charging / full.
2. Unplug the house telephone's cable from the wall socket and plug it into
   LineGuard's **PHONE** socket. Connect LineGuard's **LINE** socket to the
   wall socket with a second cable.
3. Lift the house phone: you must hear the normal dial tone. With the device
   at rest, the phone is wired straight to the line through relay K3's
   resting contacts.
4. Point the camera at the area to watch: a door or hallway, 2-6 m away. Do
   not point it at a window (sunlight and car lights) or at a heater (the PIR
   reacts to warm air).
5. Hide the **arm switch** (S2) where a stranger will not find it quickly, but
   you can reach it within the 30 s entry delay.

When the battery is inserted, the device runs a self test (camera check). If
the camera sends no picture and a number is saved, it sends code 4.

## 3.3 Entering your mobile number with the house telephone

1. Press the **SETUP** key on the device. Relay K3 clicks: the house phone is
   now connected to the device instead of the line.
2. Lift the house phone's handset. You hear **two short beeps**: the device is
   listening.
3. Type your mobile number and finish with **#**:
   `13800138000#`
4. You hear a **long beep** (saved), then the number is read back as
   beeps: digit 3 = 3 short beeps, digit 0 = 10 short beeps, a pause between
   digits. To stop the read-back, press any key.
5. Hang up. After about half a second the device leaves setup mode and the
   phone is connected to the line again. Setup mode also ends by itself
   after 3 minutes without a key.

All commands (type them in setup mode):

| Keys | Action |
|---|---|
| `<number>#` | save as mobile number 1 |
| `*1<number>#` | save as mobile number 1 |
| `*2<number>#` | save as mobile number 2 (the device then calls both, one after the other) |
| `*1#` / `*2#` | delete number 1 / 2 |
| `*7#` | read back all saved numbers (beeps: the slot number, a long beep, then the digits) |
| `*8#` | test: after you hang up, the device sends code 2 (two calls) |
| `*0#` | delete all numbers |
| `**` | start the current entry again |
| (3 low beeps) | error: unknown command or a number longer than 20 digits |

Dial the number exactly as you would dial it from this home phone (with a
leading 0 or area code if your network needs one for mobile numbers).

Numbers are stored in flash with a checksum and survive a flat battery.

## 3.4 Setting up the Android app

1. Install `lineguard.apk` (see [09_android_app.md](09_android_app.md)).
2. Open LineGuard. Type the **home landline number** and press **Save
   number**. Any format works (`010-12345678`, `+86 10 1234 5678`,
   `12345678`): only the last 7-8 digits are compared.
3. Press **1. Make LineGuard the call-screening app** and accept.
4. Press **2. Allow notifications and contacts** and allow both. If you do not
   allow contacts, do not save the home number in your contacts.
5. Press **Show a sample alarm** to hear the alarm sound.
6. In setup mode on the house phone, type `*8#` and hang up. About 10-40 s
   later your phone shows "Test from the home device" in the notifications.
   It does not ring.

If the test does not arrive, the app shows the **last incoming number that was
NOT the home number**. If that is your home line written differently, press
**Use that number as the home number**.

## 3.5 Daily use

| You want to | Do this |
|---|---|
| Leave the house | Switch the arm switch ON. The LED blinks 3 times. You have 60 s to leave (exit delay) |
| Come home | Within 30 s, switch the arm switch OFF. The LED blinks during the entry delay |
| Know what happened | Open the app: History |
| Charge | USB cable to the device; it keeps working while charging |

**Calling your mobile from the house phone.** Call as usual. The app rejects
the first call from home, because it cannot tell it from an alert call: you
hear the call fail. **Call again within 25 s: this time the mobile rings
normally.** The mobile user may briefly see a "person detected" notification
for the first try; it disappears when your second call arrives.

While the device is disarmed, the PIR sensor has no power. The device does
not wake for motion at all, which saves battery.

## 3.6 What the notifications mean

| Notification | Meaning | What to do |
|---|---|---|
| **ALARM: person detected at home** (alarm sound) | 1 call: the camera confirmed a person (or the PIR fired in the dark) | Check your home; call a neighbour or the police if needed |
| ... "repeat" | The device repeats each person alert once after 3 minutes | Nothing new |
| Test from the home device | 2 calls: you typed `*8#` | Everything works |
| Home device: battery low | 3 calls: battery below 3.45 V | Charge within a few days |
| Home device: fault (camera) | 4 calls: no picture from the camera at start-up | Check the camera's video (yellow RCA) and 12 V cables |

The first call of a code always shows "person detected". If more calls follow
(they come about a minute apart), the notification changes to the right code.
Codes 2-4 are rare: a test you asked for, or at most once a day.

A "person detected" notification that disappears again a few seconds later
was someone at home calling you (they called twice, see 3.5). The history
then shows "Call from home let through".

## 3.7 Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| Phone rings for the device's calls | App not the call-screening app; home number wrong; home number in contacts without the contacts permission | Steps 3.4.2-3.4.4 |
| No notification at all | Caller ID not sent by the home line; mobile number wrong; device cannot get a dial tone | Test 3.1; `*7#` read-back; debug port log ([07_bring_up_and_testing.md](07_bring_up_and_testing.md)) |
| Family members cannot reach the mobile from the house phone | The app rejects calls from home | Call twice: the second call within 25 s rings (3.5) |
| Notification arrives late | The family was using the telephone: the device waits for the line | Normal (see [02](02_how_it_stays_out_of_the_way.md)) |
| False alarms | PIR sees heaters, sun, pets; camera thresholds | Move the device; tune `LG_VIS_*` in `lg_config.h` ([05](05_person_detection.md)) |
| House phone dead | Device on the line side wired wrong | Unplug the device and connect the phone directly; check K3 wiring |
