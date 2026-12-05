// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.content.res.Configuration;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.WindowManager;

import java.lang.ref.WeakReference;
import java.util.ArrayList;
import java.util.List;

/**
 * What a call of the OpenPGP API asks of the person (OpenPgpApiService):
 * started by the calling mail application for a result, in its own task,
 * over its window. It asks in Android's own dialogs, with words the native
 * side wrote (translated there), and returns the call's Intent, with the
 * choice made, for the caller to send again.
 *
 * GpgFrontend's own activity cannot do this: it is a single task of its own,
 * and Android cancels a result asked of one at once.
 */
public final class OpenPgpApiActivity extends Activity {
    static final String EXTRA_DATA = "com.bktus.gpgfrontend.openpgp.DATA";
    static final String EXTRA_MODE = "com.bktus.gpgfrontend.openpgp.MODE";
    static final String EXTRA_TEXTS = "com.bktus.gpgfrontend.openpgp.TEXTS";
    static final String EXTRA_CHOICE_IDS = "com.bktus.gpgfrontend.openpgp.CHOICE_IDS";
    static final String EXTRA_CHOICE_LABELS = "com.bktus.gpgfrontend.openpgp.CHOICE_LABELS";
    static final String EXTRA_CHOICE_CHECKED = "com.bktus.gpgfrontend.openpgp.CHOICE_CHECKED";
    static final String EXTRA_UNLOCK_FPR = "com.bktus.gpgfrontend.openpgp.UNLOCK_FPR";
    static final String EXTRA_CALLER = "com.bktus.gpgfrontend.openpgp.CALLER";
    static final String EXTRA_CALLER_CERT = "com.bktus.gpgfrontend.openpgp.CALLER_CERT";
    static final String EXTRA_CALLER_LABEL = "com.bktus.gpgfrontend.openpgp.CALLER_LABEL";

    /** texts[] in OpenPgpApiInteraction's order (PlatformOpenPgpApi.h). */
    private static final int TITLE = 0;
    private static final int MESSAGE = 1;
    private static final int OK = 2;
    private static final int CANCEL = 3;

    /** GpgFrontend's activity, started to open GpgFrontend, returns here. */
    static final String EXTRA_FOR_API = "com.bktus.gpgfrontend.openpgp.FOR_API";

    private static WeakReference<OpenPgpApiActivity> host = new WeakReference<>(null);
    private static int lastUnlock;
    private static int waitingUnlock;
    /**
     * Those waiting for a key to be unlocked, each for a call of its caller,
     * which may call again at once (a mail application decrypting two
     * messages): one prompt asks for them all, over the one in front, and
     * its answer ends them all. On Android's main thread.
     */
    private static final List<OpenPgpApiActivity> unlocking = new ArrayList<>();
    /** The key the prompt up asks for, while one is up. */
    private static String unlockingFpr;

    private Intent data;
    private AlertDialog dialog;
    private Runnable started;
    private boolean leftToStart;
    private boolean done;

    /**
     * Ask the native side to unlock the key @p fpr for the next call of
     * @p caller (its name), whose action is @p action.
     */
    private static native void nativeUnlock(String fpr, String caller, String action,
                                            int request);

    /** The person allowed the application @p pkg (signed with @p cert). */
    private static native void nativeAllow(String pkg, String cert, String label);

    /**
     * The activity prompts show over while it asks; null when none does.
     * Called by the native side (AndroidUnlock.cpp) for every prompt.
     */
    static Activity host() {
        final OpenPgpApiActivity activity = host.get();
        return activity != null && !activity.isFinishing() ? activity : null;
    }

    /**
     * The native side's answer to nativeUnlock(): held, or not. Each caller
     * waiting asks again: a key unlocked for one is held for the others, and
     * one that needs another key is asked for it then.
     */
    static void unlocked(int request, boolean ok) {
        new Handler(Looper.getMainLooper()).post(() -> {
            if (request != waitingUnlock) return;
            unlockingFpr = null;
            for (OpenPgpApiActivity activity : new ArrayList<>(unlocking)) {
                if (ok) {
                    activity.finishWith(activity.data);
                } else {
                    activity.cancel();
                }
            }
        });
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // Key lists and passphrases: kept out of screenshots and Recents.
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);

        final Intent started = getIntent();
        data = dataOf(started);
        if (data == null) {
            cancel();
            return;
        }

        switch (started.getIntExtra(EXTRA_MODE, 0)) {
            case OpenPgpApiService.INTERACTION_START:
                start();
                break;
            case OpenPgpApiService.INTERACTION_ALLOW:
                allow(started);
                break;
            case OpenPgpApiService.INTERACTION_CHOOSE_SIGN_KEY:
                choose(started, false);
                break;
            case OpenPgpApiService.INTERACTION_CHOOSE_KEYS:
                choose(started, true);
                break;
            case OpenPgpApiService.INTERACTION_UNLOCK:
                unlock(started);
                break;
            default:
                cancel();
                break;
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        // Back from GpgFrontend without it opening: the caller is told no,
        // and may ask again.
        if (leftToStart && !OpenPgpApiService.isServing()) cancel();
        // In front: the prompt shows over this one, the others being under
        // it. Android may create one under another after it, as the one in
        // front lets it be seen.
        if (unlocking.contains(this) && !done) {
            host = new WeakReference<>(this);
            SecretPromptDialog.moveTo(this);
        }
    }

    @Override
    protected void onStop() {
        super.onStop();
        if (started != null && !done) leftToStart = true;
    }

    @Override
    protected void onDestroy() {
        if (started != null) OpenPgpApiService.forgetWhenServing(started);
        if (dialog != null) dialog.dismiss();
        if (unlocking.remove(this)) {
            // The prompt goes with it; another still waiting shows it again
            // once in front (onResume()).
            final OpenPgpApiActivity next =
                    unlocking.isEmpty() ? null : unlocking.get(unlocking.size() - 1);
            if (next != null) {
                SecretPromptDialog.moveTo(next);
            } else {
                SecretPromptDialog.dropOver(this);
                unlockingFpr = null;
            }
            if (host.get() == this) host = new WeakReference<>(next);
        }
        super.onDestroy();
    }

    /** The call's Intent; getParcelableExtra(String, Class) needs API 33. */
    @SuppressWarnings("deprecation")
    private static Intent dataOf(Intent started) {
        return started.getParcelableExtra(EXTRA_DATA);
    }

    /** Open GpgFrontend, and come back once it serves calls. */
    private void start() {
        if (OpenPgpApiService.isServing()) {
            finishWith(data);
            return;
        }
        started = () -> finishWith(data);
        OpenPgpApiService.whenServing(started);
        final Intent open = new Intent(this, GpgFrontendActivity.class);
        open.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        open.putExtra(EXTRA_FOR_API, true);
        startActivity(open);
    }

    private void allow(Intent started) {
        final String[] texts = started.getStringArrayExtra(EXTRA_TEXTS);
        if (texts == null || texts.length <= CANCEL) {
            cancel();
            return;
        }
        final String pkg = started.getStringExtra(EXTRA_CALLER);
        final String cert = started.getStringExtra(EXTRA_CALLER_CERT);
        final String label = started.getStringExtra(EXTRA_CALLER_LABEL);
        show(builder().setTitle(texts[TITLE])
                .setMessage(texts[MESSAGE])
                .setPositiveButton(texts[OK], (d, which) -> {
                    nativeAllow(pkg, cert, label);
                    finishWith(data);
                })
                .setNegativeButton(texts[CANCEL], (d, which) -> cancel()));
    }

    private void choose(Intent started, boolean several) {
        final String[] texts = started.getStringArrayExtra(EXTRA_TEXTS);
        final long[] ids = started.getLongArrayExtra(EXTRA_CHOICE_IDS);
        final String[] labels = started.getStringArrayExtra(EXTRA_CHOICE_LABELS);
        final boolean[] checked = started.getBooleanArrayExtra(EXTRA_CHOICE_CHECKED);
        if (texts == null || texts.length <= CANCEL || ids == null || labels == null
                || checked == null || ids.length != labels.length
                || ids.length != checked.length || ids.length == 0) {
            cancel();
            return;
        }

        final AlertDialog.Builder builder = builder().setTitle(texts[TITLE])
                .setNegativeButton(texts[CANCEL], (d, which) -> cancel());
        if (several) {
            builder.setMultiChoiceItems(labels, checked,
                    (d, which, isChecked) -> checked[which] = isChecked);
            builder.setPositiveButton(texts[OK], (d, which) -> {
                final List<Long> chosen = new ArrayList<>();
                for (int i = 0; i < ids.length; ++i) {
                    if (checked[i]) chosen.add(ids[i]);
                }
                final long[] selected = new long[chosen.size()];
                for (int i = 0; i < selected.length; ++i) selected[i] = chosen.get(i);
                data.putExtra(OpenPgpApiService.EXTRA_KEY_IDS_SELECTED, selected);
                finishWith(data);
            });
        } else {
            int first = 0;
            for (int i = 0; i < checked.length; ++i) {
                if (checked[i]) {
                    first = i;
                    break;
                }
            }
            final int[] chosen = {first};
            builder.setSingleChoiceItems(labels, first, (d, which) -> chosen[0] = which);
            builder.setPositiveButton(texts[OK], (d, which) -> {
                data.putExtra(OpenPgpApiService.EXTRA_SIGN_KEY_ID, ids[chosen[0]]);
                finishWith(data);
            });
        }
        show(builder);
    }

    private void unlock(Intent started) {
        final String fpr = started.getStringExtra(EXTRA_UNLOCK_FPR);
        if (fpr == null || !OpenPgpApiService.isServing()) {
            cancel();
            return;
        }
        unlocking.add(this);
        host = new WeakReference<>(this);
        // Asked for already: the prompt up answers this one too.
        if (fpr.equals(unlockingFpr)) return;
        unlockingFpr = fpr;
        waitingUnlock = ++lastUnlock;
        // The native side asks over the one in front (host()) and answers
        // with unlocked().
        final String caller = started.getStringExtra(EXTRA_CALLER_LABEL);
        final Intent data = dataOf(started);
        final String action = data != null ? data.getAction() : null;
        nativeUnlock(fpr, caller != null ? caller : "", action != null ? action : "",
                waitingUnlock);
    }

    private AlertDialog.Builder builder() {
        final boolean night = (getResources().getConfiguration().uiMode
                & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
        return new AlertDialog.Builder(this, night
                ? android.R.style.Theme_DeviceDefault_Dialog_Alert
                : android.R.style.Theme_DeviceDefault_Light_Dialog_Alert)
                .setOnCancelListener(d -> cancel());
    }

    private void show(AlertDialog.Builder builder) {
        dialog = builder.create();
        dialog.setCanceledOnTouchOutside(false);
        dialog.getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
        dialog.show();
    }

    private void finishWith(Intent result) {
        if (done) return;
        done = true;
        setResult(RESULT_OK, result);
        finish();
    }

    private void cancel() {
        if (done) return;
        done = true;
        setResult(RESULT_CANCELED);
        finish();
    }
}
