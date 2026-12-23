/*
 * BurstDecoderTest.java -- plain-Java test, no JUnit needed (offline).
 * BurstDecoderTest.java —— 纯 Java 测试，不需要 JUnit（离线可用）。
 * Run / 运行: javac -d out BurstDecoder.java BurstDecoderTest.java && java -cp out com.lineguard.app.BurstDecoderTest
 */
package com.lineguard.app;

public final class BurstDecoderTest {
    private static int fails = 0, passes = 0;

    private static void check(boolean ok, String what) {
        if (ok) passes++; else { fails++; System.out.println("FAIL: " + what); }
    }

    public static void main(String[] a) {
        BurstDecoder.State s = new BurstDecoder.State();
        long t = 1_000_000L;

        /* Person: one call. / 有人：一次来电。 */
        BurstDecoder.Result r = BurstDecoder.onHomeCall(s, t);
        check(r.newBurst && r.count == 1 && !r.repeat, "person burst");

        /* Test: two calls 45 s apart (device minimum), 10 minutes later -> new burst, count 2.
         * 测试：10 分钟后两次来电，间隔 45 s（设备最小值）→ 新的一组，次数 2。 */
        t += 10 * 60_000L;
        r = BurstDecoder.onHomeCall(s, t);
        check(r.newBurst && r.count == 1 && !r.ringThrough, "new burst after a long gap");
        r = BurstDecoder.onHomeCall(s, t + 45_000L);
        check(!r.newBurst && r.count == 2 && !r.ringThrough, "second call joins the burst");

        /* Low battery: three calls up to 105 s apart (device worst case). / 电量低：三次来电，间隔最长 105 s。 */
        t += 3600_000L;
        BurstDecoder.onHomeCall(s, t);
        BurstDecoder.onHomeCall(s, t + 105_000L);
        r = BurstDecoder.onHomeCall(s, t + 210_000L);
        check(r.count == 3 && !r.ringThrough, "three calls -> code 3");
        check(BurstDecoder.open(s, t + 210_000L + 120_000L) && !BurstDecoder.open(s, t + 210_000L + 120_001L), "burst closes after 120 s");

        /* Redial rule: a person at home calls, then calls again after 10 s.
         * 重拨规则：家里有人打来，10 s 后再打一次。 */
        t += 3600_000L;
        r = BurstDecoder.onHomeCall(s, t);
        long firstId = r.burstId;
        check(r.newBurst && r.count == 1 && !r.ringThrough, "first try is rejected (looks like a person alert)");
        r = BurstDecoder.onHomeCall(s, t + 10_000L);
        check(r.ringThrough && r.cancelled && r.burstId == firstId && r.count == 0, "redial rings and removes the alert");
        r = BurstDecoder.onHomeCall(s, t + 30_000L);
        check(r.ringThrough && !r.changed, "third call 20 s after a call that rang also rings");
        r = BurstDecoder.onHomeCall(s, t + 25_000L + 30_000L + 1);
        check(!r.ringThrough && r.newBurst && r.count == 1 && !r.repeat, "a later call is a new alert, with sound");
        r = BurstDecoder.onHomeCall(s, t + 55_001L + 25_001L);
        check(!r.ringThrough && r.count == 2, "25.001 s is outside the window");

        /* Exactly 25 s still rings; the device's 45 s never does. / 正好 25 s 仍放行；设备的 45 s 永远不会。 */
        t += 3600_000L;
        BurstDecoder.onHomeCall(s, t);
        r = BurstDecoder.onHomeCall(s, t + 25_000L);
        check(r.ringThrough && r.cancelled, "25 s is inside the window");

        /* Someone calls in the middle of a device burst: the burst loses their first try only.
         * 设备发送一组呼叫期间有人打来：这一组只去掉他们的第一次尝试。 */
        t += 3600_000L;
        BurstDecoder.onHomeCall(s, t);                        /* device call 1 / 设备第 1 次 */
        BurstDecoder.onHomeCall(s, t + 50_000L);              /* person's first try / 此人第一次尝试 */
        r = BurstDecoder.onHomeCall(s, t + 60_000L);          /* person again / 此人再打 */
        check(r.ringThrough && r.changed && !r.cancelled && r.count == 1, "burst keeps the device call");
        r = BurstDecoder.onHomeCall(s, t + 100_000L);         /* device call 2 / 设备第 2 次 */
        check(!r.ringThrough && r.count == 2, "device call 2 still counts -> code 2");

        /* Person alert, then the device's repeat 3 minutes later. / 人员报警，3 分钟后设备重复。 */
        t += 3600_000L;
        r = BurstDecoder.onHomeCall(s, t);
        check(r.count == 1 && !r.repeat, "person");
        r = BurstDecoder.onHomeCall(s, t + 180_000L);
        check(r.newBurst && r.count == 1 && r.repeat, "repeat recognised");
        r = BurstDecoder.onHomeCall(s, t + 180_000L + 30 * 60_000L);
        check(r.newBurst && !r.repeat, "30 min later is not a repeat");

        /* Clock moved backwards: start a new burst, do not crash. / 时钟回拨：开始新的一组，不崩溃。 */
        r = BurstDecoder.onHomeCall(s, 5_000L);
        check(r.newBurst && !r.ringThrough, "clock moved back");

        /* Number matching / 号码匹配 */
        check(BurstDecoder.sameNumber("+86 10 1234 5678", "010-12345678"), "+86 vs 010-");
        check(BurstDecoder.sameNumber("12345678", "01012345678"), "local vs full");
        check(BurstDecoder.sameNumber("0755 8765432", "+867558765432"), "7-digit local");
        check(!BurstDecoder.sameNumber("01012345678", "01012345679"), "different numbers");
        check(!BurstDecoder.sameNumber("", "12345678"), "empty never matches");
        check(!BurstDecoder.sameNumber("12345", "12345"), "too short never matches");

        System.out.println(passes + " passed, " + fails + " failed");
        if (fails > 0) System.exit(1);
    }
}
