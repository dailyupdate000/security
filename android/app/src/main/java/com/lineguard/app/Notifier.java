/*
 * Notifier.java -- the notifications the user sees.
 * Notifier.java —— 用户看到的通知。
 *
 * "alerts" channel: high importance with the alarm sound, for PERSON.
 * "status" channel: normal importance, for test / low battery / fault /
 * repeats and for corrections when more calls arrive.
 * "alerts" 频道：高优先级，带报警声，用于“有人”。
 * "status" 频道：普通优先级，用于测试/电量低/故障/重复，以及收到更多来电后的更正。
 */
package com.lineguard.app;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.media.AudioAttributes;
import android.media.RingtoneManager;

public final class Notifier {
    static final String CH_ALERT = "alerts";
    static final String CH_STATUS = "status";

    private Notifier() {}

    static void createChannels(Context c) {
        NotificationManager nm = c.getSystemService(NotificationManager.class);
        NotificationChannel a = new NotificationChannel(CH_ALERT, c.getString(R.string.ch_alert), NotificationManager.IMPORTANCE_HIGH);
        a.setSound(RingtoneManager.getDefaultUri(RingtoneManager.TYPE_ALARM),
                new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ALARM)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build());
        a.enableVibration(true);
        nm.createNotificationChannel(a);
        nm.createNotificationChannel(new NotificationChannel(CH_STATUS, c.getString(R.string.ch_status), NotificationManager.IMPORTANCE_DEFAULT));
    }

    static String codeText(Context c, int code) {
        switch (code) {
            case BurstDecoder.CODE_PERSON: return c.getString(R.string.code_person);
            case BurstDecoder.CODE_TEST: return c.getString(R.string.code_test);
            case BurstDecoder.CODE_LOW_BATTERY: return c.getString(R.string.code_low_battery);
            case BurstDecoder.CODE_FAULT: return c.getString(R.string.code_fault);
            default: return c.getString(R.string.code_unknown, code);
        }
    }

    /** Remove the notification of a burst that was a person calling. / 撤销其实是有人打电话的那一组的通知。 */
    static void cancel(Context c, long burstId) {
        c.getSystemService(NotificationManager.class).cancel((int) (burstId & 0x7FFFFFFF));
    }

    /** Show or update the notification of one burst. / 显示或更新某一组的通知。 */
    static void show(Context c, BurstDecoder.Result r) {
        createChannels(c);
        boolean alarm = r.count == BurstDecoder.CODE_PERSON && !r.repeat;
        String title = codeText(c, r.count);
        String text;
        if (r.repeat) text = c.getString(R.string.text_repeat);
        else if (r.count == 1) text = c.getString(R.string.text_first_call);
        else text = c.getString(R.string.text_calls, r.count);

        Intent open = new Intent(c, MainActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TOP);
        PendingIntent pi = PendingIntent.getActivity(c, 0, open, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
        Notification n = new Notification.Builder(c, alarm ? CH_ALERT : CH_STATUS)
                .setSmallIcon(R.drawable.ic_alert)
                .setContentTitle(title)
                .setContentText(text)
                .setStyle(new Notification.BigTextStyle().bigText(text))
                .setCategory(alarm ? Notification.CATEGORY_ALARM : Notification.CATEGORY_STATUS)
                .setWhen(System.currentTimeMillis())
                .setShowWhen(true)
                .setAutoCancel(true)
                .setOnlyAlertOnce(!r.newBurst)
                .setContentIntent(pi)
                .build();
        c.getSystemService(NotificationManager.class).notify((int) (r.burstId & 0x7FFFFFFF), n);
    }
}
