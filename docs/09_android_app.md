**English** | [简体中文](09_android_app.zh-CN.md)

# 9. The Android app

Source: `android/app/src/main`. Package `com.lineguard.app`, minimum
Android 10 (API 29), target API 34. Java, Android framework only.

## 9.1 Files

| File | Job |
|---|---|
| `HomeCallScreeningService.java` | Called by Android before an incoming call rings. Home number → reject silently and count; any other number → allow untouched |
| `BurstDecoder.java` | Pure Java: groups calls into bursts (a 120 s gap ends a burst), counts them, recognises the 3-minute repeat, applies the redial rule (a home call within 25 s of the previous one rings), compares phone numbers by their last 7-8 digits |
| `Notifier.java` | Two channels: "Alarms" (high importance, alarm sound) for a person, "Status" for the rest |
| `Store.java` | Home number, burst state and history in SharedPreferences, on the phone only |
| `MainActivity.java` | One screen: status, home number, buttons for the role and permissions, sample alarm, history |
| `res/values/strings.xml`, `res/values-zh-rCN/strings.xml` | English and Chinese text; the phone's language picks one |
| `app/src/test/.../BurstDecoderTest.java` | 23 checks (including the redial rule), plain Java, run by `build_offline.ps1` |

## 9.2 Permissions, and why

| Permission | Why | If refused |
|---|---|---|
| Call-screening **role** (not a permission; granted by the user in a system dialog) | Lets Android ask the app about each incoming call before it rings | The app sees nothing; the phone rings for the device's calls |
| `POST_NOTIFICATIONS` (Android 13+) | Show the alarm | No visible alarm (history still recorded) |
| `READ_CONTACTS` (optional) | Android only passes calls from numbers *in Contacts* to a screening app that holds it | Do not save the home number in Contacts |
| **No** `INTERNET` | Nothing ever leaves the phone | - |

## 9.3 Rules from the Android reference (saved in `docs/standards`)

Quoted from `android_CallScreeningService.txt`:

- "For incoming calls, a CallScreeningService MUST call this method within 5
  seconds". The app responds first, then saves and notifies.
- "Calls to this method are ignored unless the Call.Details.getCallDirection()
  is Call.Details.DIRECTION_INCOMING". The app ignores outgoing calls.
- "only calls which are not in the user's contacts are passed for screening,
  unless the CallScreeningService holds the Manifest.permission.READ_CONTACTS
  permission".
- Calls with a restricted / unknown presentation (hidden number) "are not
  provided to the CallScreeningService".
- "Calls which are blocked/rejected will be logged to the system call log
  with a call type of CallLog.Calls.BLOCKED_TYPE".
- From `android_CallScreeningService.CallResponse.Builder.txt`:
  `setSkipCallLog` is only honoured for carrier and system apps, so it is set
  but has no effect; `setSkipNotification` prevents the missed-call
  notification.

## 9.4 Building and installing

See [08_build_offline.md](08_build_offline.md) §8.6. Then either:

- `adb install -r android\build\lineguard.apk`, or
- copy the APK to the phone and open it (allow "install unknown apps" for
  the file manager).

The APK is signed with a local debug key (`android/debug.keystore`, made on
the first build). Keep that file: an update must be signed with the same key.

## 9.5 Keeping the codes in step with the firmware

| Code | Firmware (`lg_config.h`) | App (`BurstDecoder.java`) |
|---|---|---|
| 1 | `LG_CODE_PERSON` | `CODE_PERSON` |
| 2 | `LG_CODE_TEST` | `CODE_TEST` |
| 3 | `LG_CODE_LOW_BATTERY` | `CODE_LOW_BATTERY` |
| 4 | `LG_CODE_FAULT` | `CODE_FAULT` |
| gap | `LG_CALL_GAP_MS` 45 s on-hook, `LG_BURST_RESUME_MAX_MS` 80 s → calls reach the phone about 45-105 s apart | `BURST_GAP_MS` 120 s (`LG_APP_BURST_END_MS`) |
| redial | our calls are always > 25 s apart (compile-time check in dialer.c) | `REDIAL_WINDOW_MS` 25 s (`LG_APP_REDIAL_MS`) |
| codes apart | `LG_BURST_SEP_S` 150 s between two codes to one number | must be > `BURST_GAP_MS` |
| repeat | `LG_REPEAT_DELAY_S` 180 s | `REPEAT_WINDOW_MS` 10 min |

If you change one side, change the other.
