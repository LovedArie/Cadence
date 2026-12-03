package app.cadence.calendar;

import android.app.Activity;
import android.app.AlarmManager;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.os.Build;

import java.util.Map;

/**
 * Local reminders (UC-21). Called from C++ (services/Platform.cpp).
 *
 * Each waiting reminder is one alarm plus one line in a private
 * preferences file, so the alarms can be set again after a restart. The
 * text is whatever C++ decided: discreet by default, and never more than
 * she allowed in Settings. Nothing here reads her log.
 */
public final class Reminders {
    static final String CHANNEL = "reminders";
    static final String STORE = "reminders";
    static final String EXTRA_ID = "id";
    static final String EXTRA_TITLE = "title";
    static final String EXTRA_TEXT = "text";

    private Reminders() {}

    /** Shows the reminder at {@code atMillis} (inexact: Android may delay it a little). */
    public static void schedule(Context context, int id, long atMillis, String title, String text) {
        store(context).edit().putString(Integer.toString(id), atMillis + "\n" + title + "\n" + text).apply();
        setAlarm(context, id, atMillis, title, text);
    }

    /** Cancels every waiting reminder. */
    public static void cancelAll(Context context) {
        SharedPreferences store = store(context);
        AlarmManager alarms = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        for (String key : store.getAll().keySet()) {
            try {
                alarms.cancel(alarmIntent(context, Integer.parseInt(key), "", ""));
            } catch (NumberFormatException ignored) {
            }
        }
        store.edit().clear().apply();
    }

    /** After a restart: set the alarms that are still ahead, drop the rest. */
    static void restore(Context context) {
        SharedPreferences store = store(context);
        SharedPreferences.Editor editor = store.edit();
        long now = System.currentTimeMillis();
        for (Map.Entry<String, ?> entry : store.getAll().entrySet()) {
            String[] parts = String.valueOf(entry.getValue()).split("\n", 3);
            try {
                long at = Long.parseLong(parts[0]);
                if (parts.length == 3 && at > now)
                    setAlarm(context, Integer.parseInt(entry.getKey()), at, parts[1], parts[2]);
                else
                    editor.remove(entry.getKey());
            } catch (NumberFormatException e) {
                editor.remove(entry.getKey());
            }
        }
        editor.apply();
    }

    static void forget(Context context, int id) {
        store(context).edit().remove(Integer.toString(id)).apply();
    }

    /** Shows a notification now. Tapping it opens Cadence. */
    public static void show(Context context, int id, String title, String text) {
        NotificationManager manager =
                (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        manager.createNotificationChannel(
                new NotificationChannel(CHANNEL, "Reminders", NotificationManager.IMPORTANCE_DEFAULT));
        Intent open = context.getPackageManager().getLaunchIntentForPackage(context.getPackageName());
        PendingIntent tap = PendingIntent.getActivity(context, 0, open,
                PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        Notification notification = new Notification.Builder(context, CHANNEL)
                .setSmallIcon(android.R.drawable.ic_menu_my_calendar)
                .setContentTitle(title)
                .setContentText(text)
                .setContentIntent(tap)
                .setAutoCancel(true)
                // The lock screen shows that there is a reminder, not what it says.
                .setVisibility(Notification.VISIBILITY_PRIVATE)
                .build();
        manager.notify(id, notification);
    }

    public static boolean allowed(Context context) {
        if (Build.VERSION.SDK_INT >= 33
                && context.checkSelfPermission("android.permission.POST_NOTIFICATIONS")
                        != PackageManager.PERMISSION_GRANTED)
            return false;
        NotificationManager manager =
                (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        return manager.areNotificationsEnabled();
    }

    /** Asks Android to show its own "allow notifications?" question. */
    public static void ask(Activity activity) {
        if (Build.VERSION.SDK_INT >= 33)
            activity.requestPermissions(new String[] {"android.permission.POST_NOTIFICATIONS"}, 7);
    }

    private static SharedPreferences store(Context context) {
        return context.getSharedPreferences(STORE, Context.MODE_PRIVATE);
    }

    private static PendingIntent alarmIntent(Context context, int id, String title, String text) {
        Intent intent = new Intent(context, ReminderReceiver.class)
                .putExtra(EXTRA_ID, id)
                .putExtra(EXTRA_TITLE, title)
                .putExtra(EXTRA_TEXT, text);
        return PendingIntent.getBroadcast(context, id, intent,
                PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
    }

    private static void setAlarm(Context context, int id, long atMillis, String title, String text) {
        AlarmManager alarms = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        alarms.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, atMillis,
                alarmIntent(context, id, title, text));
    }
}
