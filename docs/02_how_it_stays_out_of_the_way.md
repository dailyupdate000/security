**English** | [简体中文](02_how_it_stays_out_of_the_way.zh-CN.md)

# 2. How LineGuard stays out of the way of the telephone and the mobile phone

This document answers three questions:

1. Does the device affect normal use of the house telephone?
2. Does it disturb the person carrying the mobile phone?
3. **How can it send an alert while the telephone is being used?**

All rules below are implemented in `firmware/core/dialer.c` and checked by the
scenario tests in `tests/host/test_main.c`. In those tests the simulated house
counts a "violation" whenever the device takes the line at a forbidden moment.

## 2.1 One telephone line carries one call

A home analog line is a single pair of wires to the exchange. While one call
is on it, nobody can make a second call over it. This is physics, not a
limit of this design. So when the telephone is in use, the device has only
three choices:

| Choice | Effect on the family | Effect on the alert |
|---|---|---|
| a. Cut the family's call ("line seizure", as some commercial alarm panels do) | Their call is dropped | Alert goes out at once |
| b. Play tones into their call | They hear beeps; the far party too | The mobile still gets nothing, because the line is busy with another call |
| c. **Wait silently and send as soon as the line is free** | **None** | Delayed by the length of the call |

**LineGuard uses c.** You asked that normal use is not affected, and (a) and
(b) both break that. (b) would not even help, because the alert has to go to
the mobile phone, which is not part of the family's call.

### Why the wait is acceptable

- The device only uses the line for about 10-20 seconds per call.
- When someone in the house is on the telephone, a person is at home, and is
  usually the one the alarm is about to warn. The waiting alert still goes
  out the moment they hang up.
- The longest wait is 2 hours (`LG_LINE_WAIT_MAX_S`); after that the alert
  is given up and counted as failed (it can be changed).

### How the device knows the line is in use, without disturbing the call

An idle line carries 40-60 V DC. When any telephone is lifted, the exchange's
feed resistance makes the voltage fall to about 6-12 V.

The device checks this with relay **K2** and optocoupler **U6** behind a
27 V zener diode (D25). K2 connects them for only **60 ms**.

- **Idle line (~48 V):** about 0.19 mA flows, U6 turns on, and the
  firmware reads "idle".
- **Line in use (~10 V):** the zener does not conduct and **no current
  flows**. The check therefore puts nothing on the family's call: no
  click, no tone, no load.

While waiting, the MCU checks again every 5 seconds and sleeps in between
(Stop mode, ~0.3 mA).

The check is not done during ringing. The device also waits 6.5 seconds after
the last ring (rings come 1 s on / 4 s off in China), so it can never answer
an incoming call by mistake.

### Someone lifts a house phone while the device is calling

A family member may pick up an extension while the device is dialling. The
device notices within about 50 ms in two ways:

1. **Loop current.** The device's holding circuit carries the line current
   through a 100 Ω resistor. Optocoupler U7 measures the voltage across
   it. When a second phone goes off-hook, the exchange current is shared and
   the device's part drops by about half. A drop below 70 % of the
   settled value for two 25 ms blocks means "someone picked up".
2. **Voice.** If speech is heard on the line, the device also hangs up.

It hangs up at once. The family member hears a dial tone almost immediately
and can make their call. The device then waits for the line to be free
again and repeats the call it lost.

If that call was part of a multi-call code (for example 3 calls = low
battery), the device waits 2.5 minutes, until the app has closed the cut
code. It then sends the **whole** code again, so that the app does not see a
wrong number of calls. The same happens when a house phone holds the line
for more than 80 s between two calls of a code: the app would otherwise
count the late calls as a new code. Until the whole code arrives, the app
shows the calls it has seen so far (for example "person detected" for one
call); the right code follows.

### If the device fails

- The hook relay K1 is "normally open". If the MCU stops, loses power or
  resets, K1 drops and the device leaves the line.
- An independent watchdog (about 32 s) resets the MCU if the firmware ever
  hangs, which releases K1.
- The setup relay K3 is "normally closed". The house phone is wired straight
  to the line through K3's resting contacts, so **a flat battery or a broken
  device leaves the house phone working normally**.
- Lightning and power-line faults on the phone wires are stopped by PTC fuses
  and a surge thyristor before they reach anything else (see
  [04_telephone_interface.md](04_telephone_interface.md)).

### Incoming calls are never blocked for long

During the 10-20 s of an alert call, someone calling the home hears a busy
tone, as with any short call. Between alert calls the line is free. There are
at most 4 calls per code, 45 s apart (on-hook), and at most one person alert
per 5 minutes and 12 per day (`lg_config.h`). Two codes to the same mobile are
at least 150 s apart, so the app never adds two codes into one.

The European standard ETSI ES 203 021-2 sets limits on automatic repeat
calls: at least 5 s between attempts and at most 15 repeat attempts in a
sequence. The dialer keeps to both: 45 s gaps, and at most 15 attempts per
code.

## 2.2 Not disturbing the mobile phone user

| Concern | Answer |
|---|---|
| Does the phone ring for the device's calls? | **No.** Android asks the LineGuard app *before ringing* (CallScreeningService). The app answers "reject, no notification" for the home number only. Source: saved Android reference, `docs/standards/android_CallScreeningService.txt`, section "CallScreeningService Lifecycle": the framework binds the service "when incoming calls are received (prior to ringing)". |
| What does the user see? | One notification per event. "Person detected" uses the alarm channel with sound. Test, low battery and fault use a quiet status channel. The repeat 3 minutes later updates silently. |
| Are other callers affected? | No. Every call that is not from the home number is allowed untouched. |
| Phone bill | A call that is rejected and never answered is normally not charged. **Check with your operator.** Switch off "forward to voicemail when busy / rejected". Otherwise the network answers the call with your voicemail, and that may be charged. |
| Phone battery | The app does no background work, has no polling and no internet. The system starts it only when a call arrives. |
| The call log | Android logs rejected calls as "blocked" (the saved reference says so). They appear in the dialer's call history, not as missed calls. |
| Calls from contacts | Android only passes calls from numbers *not* in your contacts to a screening app, unless the app may read contacts. The app therefore asks for READ_CONTACTS. If you refuse, do not save the home number as a contact. |
| Hidden caller ID | Calls with a hidden number never reach the screening app. The home line must present its number (主叫号码显示 / CLIP). |
| Can someone at home call the mobile from the house phone? | **Yes, by calling twice (the redial rule).** The app cannot tell a family call from an alert call: both come from the home number. The first try is rejected like an alert call: the caller hears the call fail (busy or "cannot be reached", depending on the network). **If they call again within 25 s, the phone rings normally**, and the app removes the alert their first try caused. Further calls within 25 s of a call that rang also ring. The device's own calls always reach the phone more than 25 s apart, so they are never let through. See the details below the table. |
| Phone busy with another call | The screening happens before the call is presented, so the device's call is rejected without a call-waiting beep. *Not yet confirmed on a real phone:* see [10_unconfirmed.md](10_unconfirmed.md). |

### The redial rule in detail

```
 family call   ──X rejected──(redial within 25 s)──► rings normally
                    |                                  (first try is removed from the count)
 device code 2 ──X rejected──── 45 s or more ────X rejected ──► "Test" notification
```

- Why the device's calls never ring: between two calls of one code it stays
  on-hook for 45 s (`LG_CALL_GAP_MS`), so its calls reach the phone at least
  about 45 s apart; the window is 25 s (`REDIAL_WINDOW_MS` in the app).
- What the mobile user notices for a family call: the first try looks like a
  one-call code, so the phone shows "person detected" with the alarm sound,
  and the text explains that a call from home may be the cause. When the
  redial arrives, that notification is removed and the history shows "Call
  from home let through".
- If the family member does not call again, the notification stays. When the
  device is armed and nobody should be at home, treat it as an alarm.
- Rare case: if someone at home calls within 25 s after one of the device's
  calls, the app takes that device call out of the count instead. A person
  alert is then still delivered by the repeat 3 minutes later; a code with
  several calls may show one call less.

## 2.3 What if the app is not running, or not installed?

Android starts the screening service by itself for each incoming call. The
app does not have to be open. If the app is missing or has lost the
call-screening role, the mobile simply rings. The device hears the ringback
tone and hangs up after two rings (about 10 s). You still notice the alert,
as a missed call from home.

## 2.4 Summary table: every rule, its setting, its test

| Rule | Setting (`lg_config.h`) | Test (`tests/host/test_main.c`) |
|---|---|---|
| No off-hook while ringing or < 6.5 s after a ring | `LG_NO_RING_BEFORE_MS` | scenario 3 |
| No off-hook while a house phone is in use | `LG_LINE_POLL_MS`, `LG_LINE_WAIT_MAX_S` | scenario 2 |
| Leave at once when a house phone is lifted | `LG_LOOP_DROP_RATIO`, `LG_LOOP_SETTLE_MS` | scenario 4 |
| Short calls: busy / voice / 2 x ringback / 25 s | `LG_RINGBACK_HANGUP`, `LG_CALL_MAX_MS` | scenarios 1, 7, 12 |
| Calls of one code > 25 s apart (redial window), < 120 s apart (app burst end), >= 5 s apart (ETSI) | `LG_CALL_GAP_MS`, `LG_BURST_RESUME_MAX_MS` | scenarios 8, 14 |
| Two codes to one mobile >= 150 s apart, never merged | `LG_BURST_SEP_S` | scenario 13 |
| <= 15 attempts per code | `MAX_ATTEMPTS` in dialer.c | (by construction) |
| Rate limits | `LG_PERSON_MIN_GAP_S`, `LG_PERSON_MAX_PER_DAY` | policy tests |
| DTMF timing and levels (ETSI) | `LG_DTMF_ON_MS`, `LG_DTMF_OFF_MS`, `LG_DTMF_AMPL` | DTMF tests |
