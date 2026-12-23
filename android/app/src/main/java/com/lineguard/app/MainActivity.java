/*
 * MainActivity.java -- the only screen: home number, permissions, history.
 * MainActivity.java —— 唯一的界面：家里号码、权限、历史记录。
 */
package com.lineguard.app;

import android.Manifest;
import android.app.Activity;
import android.app.role.RoleManager;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.text.format.DateFormat;
import android.widget.Button;
import android.widget.EditText;
import android.widget.TextView;
import android.widget.Toast;

import java.util.Date;

public class MainActivity extends Activity {
    private static final int REQ_ROLE = 1;
    private static final int REQ_PERMS = 2;
    private Store store;
    private EditText home;
    private TextView status, other, history;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        setContentView(R.layout.activity_main);
        store = new Store(this);
        Notifier.createChannels(this);
        home = findViewById(R.id.home_number);
        status = findViewById(R.id.status);
        other = findViewById(R.id.last_other);
        history = findViewById(R.id.history);
        home.setText(store.homeNumber());

        Button save = findViewById(R.id.save);
        save.setOnClickListener(v -> {
            String d = BurstDecoder.digits(home.getText().toString());
            if (d.length() < 6) { Toast.makeText(this, R.string.number_too_short, Toast.LENGTH_LONG).show(); return; }
            store.setHomeNumber(home.getText().toString());
            Toast.makeText(this, R.string.saved, Toast.LENGTH_SHORT).show();
            refresh();
        });
        findViewById(R.id.role).setOnClickListener(v -> requestRole());
        findViewById(R.id.perms).setOnClickListener(v -> requestPerms());
        findViewById(R.id.use_other).setOnClickListener(v -> {
            String n = store.lastOtherNumber();
            if (!n.isEmpty()) { home.setText(n); }
        });
        findViewById(R.id.demo).setOnClickListener(v -> {
            /* Shows what a PERSON alert looks like, without any call.
             * 不打电话，演示“有人”报警的样子。 */
            BurstDecoder.Result r = new BurstDecoder.Result();
            r.burstId = 0x7FFF0000L; r.count = BurstDecoder.CODE_PERSON; r.newBurst = true;
            Notifier.show(this, r);
        });
        findViewById(R.id.clear).setOnClickListener(v -> { store.clearHistory(); refresh(); });
    }

    @Override
    protected void onResume() { super.onResume(); refresh(); }

    private boolean holdsRole() {
        RoleManager rm = getSystemService(RoleManager.class);
        return rm != null && rm.isRoleHeld(RoleManager.ROLE_CALL_SCREENING);
    }

    private boolean granted(String perm) { return checkSelfPermission(perm) == PackageManager.PERMISSION_GRANTED; }

    private void requestRole() {
        RoleManager rm = getSystemService(RoleManager.class);
        if (rm == null || !rm.isRoleAvailable(RoleManager.ROLE_CALL_SCREENING)) {
            Toast.makeText(this, R.string.role_unavailable, Toast.LENGTH_LONG).show();
            return;
        }
        startActivityForResult(rm.createRequestRoleIntent(RoleManager.ROLE_CALL_SCREENING), REQ_ROLE);
    }

    private void requestPerms() {
        if (Build.VERSION.SDK_INT >= 33) requestPermissions(new String[] { Manifest.permission.READ_CONTACTS, Manifest.permission.POST_NOTIFICATIONS }, REQ_PERMS);
        else requestPermissions(new String[] { Manifest.permission.READ_CONTACTS }, REQ_PERMS);
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) { super.onActivityResult(req, res, data); refresh(); }

    @Override
    public void onRequestPermissionsResult(int req, String[] p, int[] r) { super.onRequestPermissionsResult(req, p, r); refresh(); }

    private void refresh() {
        StringBuilder s = new StringBuilder();
        s.append(holdsRole() ? getString(R.string.st_role_ok) : getString(R.string.st_role_missing)).append('\n');
        boolean notif = Build.VERSION.SDK_INT < 33 || granted(Manifest.permission.POST_NOTIFICATIONS);
        s.append(notif ? getString(R.string.st_notif_ok) : getString(R.string.st_notif_missing)).append('\n');
        s.append(granted(Manifest.permission.READ_CONTACTS) ? getString(R.string.st_contacts_ok) : getString(R.string.st_contacts_missing)).append('\n');
        s.append(store.homeNumber().isEmpty() ? getString(R.string.st_home_missing) : getString(R.string.st_home_ok, store.homeNumber()));
        status.setText(s.toString());

        String o = store.lastOtherNumber();
        other.setText(o.isEmpty() ? getString(R.string.no_other) : getString(R.string.last_other, o));

        StringBuilder h = new StringBuilder();
        for (String line : store.history()) {
            String[] f = line.split("\\|");
            if (f.length < 4) continue;
            long t = Long.parseLong(f[1]);
            int code = Integer.parseInt(f[2]);
            h.append(DateFormat.getDateFormat(this).format(new Date(t))).append(' ')
             .append(DateFormat.getTimeFormat(this).format(new Date(t))).append("  ")
             .append("R".equals(f[0]) ? getString(R.string.rang_through) : Notifier.codeText(this, code));
            if ("1".equals(f[3])) h.append(" (").append(getString(R.string.repeat_short)).append(')');
            h.append('\n');
        }
        history.setText(h.length() == 0 ? getString(R.string.no_history) : h.toString());
    }
}
