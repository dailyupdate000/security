/*
 * Store.java -- settings and history, kept on the phone only
 * (SharedPreferences). The app has no INTERNET permission: nothing leaves
 * the phone.
 * Store.java —— 设置和历史记录，只保存在手机上（SharedPreferences）。
 * App 没有 INTERNET 权限：任何数据都不会离开手机。
 */
package com.lineguard.app;

import android.content.Context;
import android.content.SharedPreferences;

import java.util.ArrayList;
import java.util.List;

public final class Store {
    private static final String PREFS = "lineguard";
    private static final int MAX_HISTORY = 100;
    private final SharedPreferences p;

    public Store(Context c) { p = c.getApplicationContext().getSharedPreferences(PREFS, Context.MODE_PRIVATE); }

    public String homeNumber() { return p.getString("home", ""); }
    public void setHomeNumber(String n) { p.edit().putString("home", n == null ? "" : n.trim()).apply(); }

    public String lastOtherNumber() { return p.getString("other", ""); }
    public void setLastOtherNumber(String n) { p.edit().putString("other", n == null ? "" : n).apply(); }

    public BurstDecoder.State state() {
        BurstDecoder.State s = new BurstDecoder.State();
        s.burstId = p.getLong("b_id", 0);
        s.burstStart = p.getLong("b_start", 0);
        s.lastCall = p.getLong("b_last", 0);
        s.count = p.getInt("b_count", 0);
        s.prevCode = p.getInt("b_prev", 0);
        s.prevStart = p.getLong("b_prevstart", 0);
        s.lastHome = p.getLong("b_home", 0);
        s.lastRang = p.getBoolean("b_rang", false);
        return s;
    }

    /* commit() (synchronous): the service may be unbound right after.
     * 使用 commit()（同步）：服务可能随即被解绑。 */
    public void saveState(BurstDecoder.State s) {
        p.edit().putLong("b_id", s.burstId).putLong("b_start", s.burstStart).putLong("b_last", s.lastCall)
                .putInt("b_count", s.count).putInt("b_prev", s.prevCode).putLong("b_prevstart", s.prevStart)
                .putLong("b_home", s.lastHome).putBoolean("b_rang", s.lastRang)
                .commit();
    }

    /** History lines: "burstId|startMs|count|repeat"; "R|timeMs|0|0" = a home call let through to ring.
     *  历史记录行；"R|时间|0|0" = 一次被放行响铃的家里来电。 */
    public void recordBurst(BurstDecoder.Result r, long startMs) {
        List<String> h = history();
        String line = r.burstId + "|" + startMs + "|" + r.count + "|" + (r.repeat ? 1 : 0);
        if (!h.isEmpty() && h.get(0).startsWith(r.burstId + "|")) h.set(0, line); else h.add(0, line);
        while (h.size() > MAX_HISTORY) h.remove(h.size() - 1);
        p.edit().putString("history", String.join("\n", h)).commit();
    }

    /** Remove the line of a burst that turned out to be a person calling. / 删除后来证明是有人打电话的那一组记录。 */
    public void removeBurst(long burstId) {
        List<String> h = history();
        h.removeIf(l -> l.startsWith(burstId + "|"));
        p.edit().putString("history", String.join("\n", h)).commit();
    }

    /** Note a home call that was let through to ring. / 记录一次被放行响铃的家里来电。 */
    public void recordRingThrough(long timeMs) {
        List<String> h = history();
        h.add(0, "R|" + timeMs + "|0|0");
        while (h.size() > MAX_HISTORY) h.remove(h.size() - 1);
        p.edit().putString("history", String.join("\n", h)).commit();
    }

    public List<String> history() {
        String s = p.getString("history", "");
        List<String> out = new ArrayList<>();
        for (String l : s.split("\n")) if (!l.isEmpty()) out.add(l);
        return out;
    }

    public void clearHistory() { p.edit().remove("history").commit(); }
}
