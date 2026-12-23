/*
 * HomeCallScreeningService.java -- Android calls this BEFORE an incoming
 * call rings. Calls from the home landline are rejected silently and turned
 * into a notification; every other call is left alone. Exception (redial
 * rule, see BurstDecoder): a home call within 25 s of the previous one is a
 * person at home calling again, and it rings normally.
 * HomeCallScreeningService.java —— Android 在来电响铃之前调用它。
 * 来自家里座机的来电被静默拒接并转换为通知；其他来电一律不受影响。
 * 例外（重拨规则，见 BurstDecoder）：距上一次家里来电 25 s 以内的来电是家里有人
 * 在重拨，它会正常响铃。
 *
 * Rules from the saved Android reference (docs/standards/android_*.txt):
 * 来自已保存的 Android 参考文档的规则（docs/standards/android_*.txt）：
 *  - respond within 5 s / 5 秒内必须响应
 *  - only DIRECTION_INCOMING calls can be rejected / 只能拒接呼入电话
 *  - calls from numbers in Contacts are only passed if the app holds
 *    READ_CONTACTS / 只有 App 拥有 READ_CONTACTS 权限时，通讯录中号码的来电才会传给它
 *  - hidden numbers are never passed: the home line must show caller ID
 *    隐藏号码永远不会传入：家里座机必须开通来电显示
 *  - rejected calls appear in the call log as "blocked"; setSkipNotification
 *    stops the missed-call notification
 *    被拒接的来电在通话记录中显示为“已拦截”；setSkipNotification 可阻止未接来电通知
 */
package com.lineguard.app;

import android.net.Uri;
import android.telecom.Call;
import android.telecom.CallScreeningService;

public class HomeCallScreeningService extends CallScreeningService {

    @Override
    public void onScreenCall(Call.Details details) {
        if (details.getCallDirection() != Call.Details.DIRECTION_INCOMING) return;   /* outgoing: nothing to do / 呼出：不处理 */
        Store store = new Store(this);
        Uri h = details.getHandle();
        String number = h == null ? "" : h.getSchemeSpecificPart();
        boolean home = BurstDecoder.sameNumber(number, store.homeNumber());

        BurstDecoder.State s = null;
        BurstDecoder.Result r = null;
        long now = System.currentTimeMillis();
        if (home) {                               /* a few ms: decide before answering Android / 只需几毫秒：先判定再回复 Android */
            s = store.state();
            r = BurstDecoder.onHomeCall(s, now);
            store.saveState(s);
        }

        CallResponse.Builder b = new CallResponse.Builder();
        if (home && !r.ringThrough) {
            /* Reject silently: no ring, no missed-call notification.
             * 静默拒接：不响铃，不显示未接来电通知。 */
            b.setDisallowCall(true).setRejectCall(true).setSkipNotification(true).setSkipCallLog(true);
        }
        respondToCall(details, b.build());       /* well inside the 5 s / 远在 5 秒之内 */

        if (!home) { store.setLastOtherNumber(number); return; }
        if (r.ringThrough) {
            /* A person at home calling: it rings; correct the alert of their first try.
             * 家里有人打来：正常响铃；更正他们第一次尝试产生的报警。 */
            store.recordRingThrough(now);
            if (r.cancelled) { store.removeBurst(r.burstId); Notifier.cancel(this, r.burstId); }
            else if (r.changed) { store.recordBurst(r, s.burstStart); Notifier.show(this, r); }
            return;
        }
        store.recordBurst(r, s.burstStart);
        Notifier.show(this, r);
    }
}
