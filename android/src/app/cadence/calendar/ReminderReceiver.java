package app.cadence.calendar;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

/** Runs when a reminder's time comes, and once after the phone restarts. */
public final class ReminderReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())) {
            Reminders.restore(context);
            return;
        }
        int id = intent.getIntExtra(Reminders.EXTRA_ID, 0);
        String title = intent.getStringExtra(Reminders.EXTRA_TITLE);
        String text = intent.getStringExtra(Reminders.EXTRA_TEXT);
        Reminders.forget(context, id);
        if (title != null && text != null && Reminders.allowed(context))
            Reminders.show(context, id, title, text);
    }
}
