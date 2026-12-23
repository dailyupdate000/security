[English](09_android_app.md) | **简体中文**

# <a id="9-the-android-app"></a>9. Android App

源代码：`android/app/src/main`。包名 `com.lineguard.app`，最低 Android 10（API 29），目标 API 34。使用 Java，仅依赖 Android 框架。

## <a id="91-files"></a>9.1 文件

| 文件 | 作用 |
|---|---|
| `HomeCallScreeningService.java` | 来电振铃之前由 Android 调用。家庭号码 → 静默拒接并计数；其他号码 → 放行，不做任何处理 |
| `BurstDecoder.java` | 纯 Java：将呼叫分组为呼叫串（间隔 120 s 即结束一串），统计次数，识别 3 分钟后的重复呼叫，执行重拨规则（距上一次家里来电 25 s 内的家里来电会响铃），按电话号码的后 7-8 位进行比较 |
| `Notifier.java` | 两个通知渠道：“Alarms”（报警，高重要性，报警铃声）用于有人闯入，“Status”（状态）用于其他情况 |
| `Store.java` | 家庭号码、呼叫串状态和历史记录保存在 SharedPreferences 中，仅存于手机本地 |
| `MainActivity.java` | 单一界面：状态、家庭号码、角色和权限按钮、示例报警、历史记录 |
| `res/values/strings.xml`、`res/values-zh-rCN/strings.xml` | 英文和中文文本；由手机的语言设置选择其一 |
| `app/src/test/.../BurstDecoderTest.java` | 23 项检查（包括重拨规则），纯 Java，由 `build_offline.ps1` 运行 |

## <a id="92-permissions-and-why"></a>9.2 权限及原因

| 权限 | 原因 | 若被拒绝 |
|---|---|---|
| 来电筛选**角色**（不是权限；由用户在系统对话框中授予） | 让 Android 在每个来电振铃前询问 App | App 什么也收不到；设备的呼叫会让手机振铃 |
| `POST_NOTIFICATIONS`（Android 13+） | 显示报警 | 没有可见报警（历史记录仍会保存） |
| `READ_CONTACTS`（可选） | 只有持有该权限的筛选 App，Android 才会把来自*通讯录中*号码的来电交给它 | 不要把家庭号码存入通讯录 |
| **不需要** `INTERNET` | 任何数据都不会离开手机 | - |

## <a id="93-rules-from-the-android-reference-saved-in-docsstandards"></a>9.3 来自 Android 参考文档的规则（保存在 `docs/standards` 中）

引自 `android_CallScreeningService.txt`：

- "For incoming calls, a CallScreeningService MUST call this method within 5
  seconds"（对于来电，CallScreeningService 必须在 5 秒内调用此方法）。App 先作出响应，然后再保存和通知。
- "Calls to this method are ignored unless the Call.Details.getCallDirection()
  is Call.Details.DIRECTION_INCOMING"（除非 Call.Details.getCallDirection() 为 Call.Details.DIRECTION_INCOMING，否则对此方法的调用将被忽略）。App 忽略去电。
- "only calls which are not in the user's contacts are passed for screening,
  unless the CallScreeningService holds the Manifest.permission.READ_CONTACTS
  permission"（只有不在用户通讯录中的来电才会交给筛选，除非 CallScreeningService 持有 Manifest.permission.READ_CONTACTS 权限）。
- 号码显示受限 / 未知（隐藏号码）的来电 "are not
  provided to the CallScreeningService"（不会提供给 CallScreeningService）。
- "Calls which are blocked/rejected will be logged to the system call log
  with a call type of CallLog.Calls.BLOCKED_TYPE"（被阻止/拒接的来电将以 CallLog.Calls.BLOCKED_TYPE 类型记录到系统通话记录中）。
- 引自 `android_CallScreeningService.CallResponse.Builder.txt`：`setSkipCallLog` 仅对运营商应用和系统应用生效，因此 App 虽然设置了它，但没有效果；`setSkipNotification` 可以阻止未接来电通知。

## <a id="94-building-and-installing"></a>9.4 构建与安装

参见 [08_build_offline.zh-CN.md](08_build_offline.zh-CN.md) §8.6。然后任选其一：

- `adb install -r android\build\lineguard.apk`，或
- 将 APK 拷贝到手机上并打开（为文件管理器开启“安装未知应用”权限）。

APK 使用本地调试密钥签名（`android/debug.keystore`，首次构建时生成）。请保留该文件：更新版本必须使用同一密钥签名。

## <a id="95-keeping-the-codes-in-step-with-the-firmware"></a>9.5 保持代码值与固件一致

| 代码 | 固件（`lg_config.h`） | App（`BurstDecoder.java`） |
|---|---|---|
| 1 | `LG_CODE_PERSON` | `CODE_PERSON` |
| 2 | `LG_CODE_TEST` | `CODE_TEST` |
| 3 | `LG_CODE_LOW_BATTERY` | `CODE_LOW_BATTERY` |
| 4 | `LG_CODE_FAULT` | `CODE_FAULT` |
| 间隔 | `LG_CALL_GAP_MS` 挂机 45 s，`LG_BURST_RESUME_MAX_MS` 80 s → 各次呼叫到达手机的间隔约为 45-105 s | `BURST_GAP_MS` 120 s（`LG_APP_BURST_END_MS`） |
| 重拨 | 本设备的呼叫间隔总是 > 25 s（dialer.c 中的编译期检查） | `REDIAL_WINDOW_MS` 25 s（`LG_APP_REDIAL_MS`） |
| 代码间隔 | `LG_BURST_SEP_S`：发往同一号码的两个代码之间 150 s | 必须 > `BURST_GAP_MS` |
| 重复 | `LG_REPEAT_DELAY_S` 180 s | `REPEAT_WINDOW_MS` 10 min |

修改其中一方时，必须同时修改另一方。
