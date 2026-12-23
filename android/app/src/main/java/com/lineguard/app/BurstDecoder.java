/*
 * BurstDecoder.java -- turns "calls from the home number" into event codes.
 * BurstDecoder.java —— 把“来自家里号码的来电”转换为事件代码。
 *
 * The device sends a code as a burst of N short calls. Its calls reach the
 * phone at least 45 s and at most about 105 s apart. A burst ends when no new
 * call comes for 120 s; the device leaves at least 150 s between two bursts.
 * Codes must match firmware/core/lg_config.h:
 *   1 = person detected, 2 = test, 3 = low battery, 4 = device fault.
 * The device repeats a person alert once after 3 minutes; a burst with the
 * same code within 10 minutes is marked as a repeat (no second alarm).
 *
 * Redial rule: the device never calls twice within 25 s, so a second home
 * call within 25 s of the last one is a person at home calling again. That
 * call rings normally, and the previous call (their first try) is taken out
 * of the count. Further calls within 25 s of a call that rang also ring.
 *
 * 设备用一组 N 次短呼叫发送代码。它的来电到达手机的间隔至少 45 s，最多约 105 s。
 * 连续 120 s 没有新来电时，这一组结束；设备在两组之间至少留出 150 s。
 * 代码必须与 firmware/core/lg_config.h 一致：
 *   1 = 检测到人，2 = 测试，3 = 电量低，4 = 设备故障。
 * 设备会在 3 分钟后重复一次人员报警；10 分钟内代码相同的一组标记为重复（不再报警）。
 *
 * 重拨规则：设备从不在 25 s 内呼叫两次，所以距上一次家里来电 25 s 以内的第二次来电
 * 一定是家里有人在重拨。这次来电正常响铃，上一次来电（他们的第一次尝试）从计数中去掉。
 * 距一次已响铃来电 25 s 以内的后续来电也会响铃。
 *
 * Pure Java (no Android classes) so it can be unit-tested on a PC.
 * 纯 Java（不用 Android 类），因此可以在 PC 上做单元测试。
 */
package com.lineguard.app;

public final class BurstDecoder {
    public static final long BURST_GAP_MS = 120_000L;
    public static final long REDIAL_WINDOW_MS = 25_000L;
    public static final long REPEAT_WINDOW_MS = 10 * 60_000L;

    public static final int CODE_PERSON = 1;
    public static final int CODE_TEST = 2;
    public static final int CODE_LOW_BATTERY = 3;
    public static final int CODE_FAULT = 4;

    /** State kept between calls (saved in SharedPreferences by Store). / 两次来电之间保存的状态（由 Store 存入 SharedPreferences）。 */
    public static final class State {
        public long burstId;        /* increases by 1 per burst / 每组加 1 */
        public long burstStart;     /* ms */
        public long lastCall;       /* ms, 0 = never / 0 = 从未 */
        public int count;           /* calls in this burst so far / 本组目前的来电次数 */
        public int prevCode;        /* final code of the previous burst / 上一组的最终代码 */
        public long prevStart;
        public long lastHome;       /* ms of the last home call of any kind, 0 = never / 最近一次家里来电（任何类型），0 = 从未 */
        public boolean lastRang;    /* that call was let through to ring / 那次来电被放行响铃 */
    }

    /** What the app should show after one more call. / 再来一次电话后 App 应显示的内容。 */
    public static final class Result {
        public long burstId;
        public int count;           /* = the code decoded so far / = 目前解出的代码 */
        public boolean newBurst;    /* first call of a burst / 一组中的第一次来电 */
        public boolean repeat;      /* same code as a burst < 10 min ago / 与 10 分钟内的一组代码相同 */
        public boolean ringThrough; /* let this call ring (redial rule) / 放行这次来电响铃（重拨规则） */
        public boolean changed;     /* ringThrough took a call out of the burst / 放行时从这一组中去掉了一次来电 */
        public boolean cancelled;   /* ...and the burst is now empty: remove its alert / ……且这一组已空：撤销其报警 */
    }

    private BurstDecoder() {}

    /** Feed one call from the home number at time nowMs. / 输入一次来自家里号码的来电（时间 nowMs）。 */
    public static Result onHomeCall(State s, long nowMs) {
        Result r = new Result();
        boolean quick = s.lastHome != 0 && nowMs >= s.lastHome && nowMs - s.lastHome <= REDIAL_WINDOW_MS;
        s.lastHome = nowMs;
        if (quick) {
            /* A person at home calling again. / 家里有人在重拨。 */
            r.ringThrough = true;
            r.burstId = s.burstId;
            if (!s.lastRang && s.count > 0) {
                s.count--;                          /* their first try was not a device call / 他们的第一次尝试不是设备的来电 */
                r.changed = true;
                if (s.count == 0) { s.lastCall = 0; r.cancelled = true; }
            }
            s.lastRang = true;
            r.count = s.count;
            return r;
        }
        s.lastRang = false;
        boolean fresh = s.lastCall == 0 || nowMs - s.lastCall > BURST_GAP_MS || nowMs < s.lastCall;
        if (fresh) {
            if (s.count > 0) { s.prevCode = s.count; s.prevStart = s.burstStart; }
            s.burstId++;
            s.burstStart = nowMs;
            s.count = 0;
            r.newBurst = true;
        }
        s.count++;
        s.lastCall = nowMs;
        r.burstId = s.burstId;
        r.count = s.count;
        r.repeat = s.prevCode == s.count && s.prevStart != 0 && s.burstStart - s.prevStart < REPEAT_WINDOW_MS;
        return r;
    }

    /** Is the burst still open (more calls may follow)? / 这一组是否仍未结束（可能还有来电）？ */
    public static boolean open(State s, long nowMs) {
        return s.lastCall != 0 && nowMs - s.lastCall <= BURST_GAP_MS;
    }

    /**
     * Do two phone numbers belong to the same line? Compares only digits and
     * only the last 7..8 of them, so "+86 10 1234 5678", "010-12345678" and
     * "12345678" all match.
     * 两个电话号码是否属于同一条线路？只比较数字，且只比较最后 7..8 位，
     * 因此 "+86 10 1234 5678"、"010-12345678" 和 "12345678" 都能匹配。
     */
    public static boolean sameNumber(String a, String b) {
        String x = digits(a), y = digits(b);
        if (x.length() < 6 || y.length() < 6) return false;
        int k = Math.min(8, Math.min(x.length(), y.length()));
        return x.substring(x.length() - k).equals(y.substring(y.length() - k));
    }

    public static String digits(String s) {
        if (s == null) return "";
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c >= '0' && c <= '9') b.append(c);
        }
        return b.toString();
    }
}
