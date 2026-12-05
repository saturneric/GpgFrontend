// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.res.ColorStateList;
import android.content.res.Configuration;
import android.content.res.TypedArray;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.text.Editable;
import android.text.InputType;
import android.text.TextUtils;
import android.text.TextWatcher;
import android.text.method.PasswordTransformationMethod;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageButton;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Switch;
import android.widget.TextView;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.Locale;

/**
 * A passphrase asked in Android's own dialog (PlatformSecretPrompt.h): its
 * field is a real EditText, so the system's selection toolbar pastes into it
 * -- which GrapheneOS allows an application denied the clipboard -- and
 * password managers fill it.
 *
 * One dialog at a time, on Android's main thread; the answer goes to
 * onSecretPromptAnswered() once, unless dismiss() took the dialog away.
 */
public final class SecretPromptDialog {
    /** texts[] in SecretPromptSpec's order. */
    private static final int TITLE = 0;
    private static final int PURPOSE = 1;
    private static final int MESSAGE = 2;
    private static final int ERROR = 3;
    private static final int LABEL = 4;
    private static final int SHOW = 5;
    private static final int OK = 6;
    private static final int CANCEL = 7;
    private static final int REMEMBER = 8;
    private static final int KEY_NAME = 9;
    private static final int KEY_EMAIL = 10;
    private static final int KEY_ID = 11;
    private static final int REPEAT = 12;
    private static final int MISMATCH = 13;

    /** A new password's autofill hint (androidx HintConstants). */
    private static final String AUTOFILL_HINT_NEW_PASSWORD = "newPassword";

    /** The application's accent (qtquickcontrols2.conf), the logo's blue. */
    private static final int ACCENT = 0xFF2A82DA;
    private static final Typeface MEDIUM = Typeface.create("sans-serif-medium", Typeface.NORMAL);

    private static AlertDialog current;
    private static EditText currentField;
    private static EditText currentRepeat;
    private static int currentRequest;
    private static boolean answered;
    /** What the dialog up shows over, and its texts: to show it again. */
    private static Activity currentActivity;
    private static String[] currentTexts;

    private SecretPromptDialog() {}

    /** The answer to @p request: the UTF-8 secret, or null when cancelled. */
    private static native void onSecretPromptAnswered(int request, byte[] secret,
                                                      boolean remember);

    public static void show(Activity activity, int request, String[] texts) {
        activity.runOnUiThread(() -> {
            dismissNow();
            // Gone meanwhile: nothing to show over, and nobody to ask.
            if (activity.isFinishing() || activity.isDestroyed()) {
                onSecretPromptAnswered(request, null, false);
                return;
            }
            build(activity, request, texts);
        });
    }

    /**
     * Show the dialog up over @p activity instead, which came in front of the
     * one it shows over: under another window, it takes no input. What was
     * typed is not carried over. On Android's main thread.
     */
    static void moveTo(Activity activity) {
        if (current == null || currentActivity == activity) return;
        if (activity.isFinishing() || activity.isDestroyed()) return;
        final int request = currentRequest;
        final String[] texts = currentTexts;
        dismissNow();
        build(activity, request, texts);
    }

    /**
     * Take the dialog away, unanswered, if it shows over @p activity, which
     * is going away. On Android's main thread.
     */
    static void dropOver(Activity activity) {
        if (current != null && currentActivity == activity) dismissNow();
    }

    /** Empty the field: what was typed does not outlive a trip away. */
    public static void clear(Activity activity) {
        activity.runOnUiThread(() -> {
            if (currentField != null) currentField.getText().clear();
            if (currentRepeat != null) currentRepeat.getText().clear();
        });
    }

    /** Take the dialog away unanswered. */
    public static void dismiss(Activity activity) {
        activity.runOnUiThread(SecretPromptDialog::dismissNow);
    }

    private static void dismissNow() {
        if (current == null) return;
        answered = true;
        if (currentField != null) currentField.getText().clear();
        if (currentRepeat != null) currentRepeat.getText().clear();
        current.dismiss();
        current = null;
        currentField = null;
        currentRepeat = null;
        currentActivity = null;
        currentTexts = null;
    }

    private static void build(Activity activity, int request, String[] texts) {
        final boolean night = (activity.getResources().getConfiguration().uiMode
                & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
        final AlertDialog.Builder builder = new AlertDialog.Builder(activity, night
                ? android.R.style.Theme_DeviceDefault_Dialog_Alert
                : android.R.style.Theme_DeviceDefault_Light_Dialog_Alert);

        // Compact: the keyboard takes half the screen under it.
        final Context context = builder.getContext();
        final int primary = themeColor(context, android.R.attr.textColorPrimary, 0xFF1C1B1F);
        final int secondary = themeColor(context, android.R.attr.textColorSecondary, 0xFF49454F);
        final int error = themeColor(context, android.R.attr.colorError, 0xFFB3261E);

        final LinearLayout layout = new LinearLayout(context);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(dp(context, 20), dp(context, 20), dp(context, 20), dp(context, 4));

        // The title, and under it what the passphrase is asked for.
        final TextView title = text(context, texts[TITLE], 20, primary);
        title.setTypeface(MEDIUM);
        title.setAccessibilityHeading(true);
        layout.addView(title, below(context, texts[PURPOSE].isEmpty() ? 16 : 4));
        if (!texts[PURPOSE].isEmpty()) {
            layout.addView(text(context, texts[PURPOSE], 14, secondary), below(context, 16));
        }

        // The key, as the application's key lists show it; no box around
        // it, so only the field below reads as something to type into.
        if (!texts[KEY_NAME].isEmpty() || !texts[KEY_EMAIL].isEmpty()
                || !texts[KEY_ID].isEmpty()) {
            layout.addView(keyRow(context, texts, primary, secondary), below(context, 16));
        }
        if (!texts[MESSAGE].isEmpty()) {
            layout.addView(text(context, texts[MESSAGE], 14, secondary), below(context, 16));
        }
        if (!texts[ERROR].isEmpty()) {
            final TextView message = text(context, texts[ERROR], 14, error);
            message.setBackground(rounded(context, withAlpha(error, 0.12f), 8));
            message.setPadding(dp(context, 12), dp(context, 8), dp(context, 12), dp(context, 8));
            layout.addView(message, below(context, 12));
        }

        // A passphrase being chosen is typed twice.
        final boolean choosing = !texts[REPEAT].isEmpty();
        final EditText field = secretField(context, texts[LABEL], primary, secondary,
                choosing, 48);
        final EditText repeat = choosing
                ? secretField(context, texts[REPEAT], primary, secondary, true, 16) : null;
        field.setImeOptions((choosing ? EditorInfo.IME_ACTION_NEXT : EditorInfo.IME_ACTION_DONE)
                | EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);

        // The eye shows what was typed, by the field's transformation alone:
        // the keyboard keeps treating it as a password's (no suggestions, no
        // learning). Read out as a check box with the "show" words. It shows
        // both fields of a passphrase being chosen.
        final boolean[] revealed = {false};
        final ImageButton eye = new ImageButton(context);
        eye.setImageResource(drawable(context, "gf_ic_visibility"));
        eye.setImageTintList(ColorStateList.valueOf(secondary));
        eye.setBackground(themeDrawable(context,
                android.R.attr.selectableItemBackgroundBorderless));
        eye.setContentDescription(texts[SHOW]);
        eye.setAccessibilityDelegate(new View.AccessibilityDelegate() {
            // setChecked(boolean): its int form is only from Android 16 on.
            @SuppressWarnings("deprecation")
            @Override public void onInitializeAccessibilityNodeInfo(
                    View host, AccessibilityNodeInfo info) {
                super.onInitializeAccessibilityNodeInfo(host, info);
                info.setClassName(CheckBox.class.getName());
                info.setCheckable(true);
                info.setChecked(revealed[0]);
            }
        });
        final Runnable showRevealed = () -> {
            reveal(field, revealed[0]);
            if (repeat != null) reveal(repeat, revealed[0]);
            eye.setImageResource(drawable(context,
                    revealed[0] ? "gf_ic_visibility_off" : "gf_ic_visibility"));
        };
        eye.setOnClickListener(view -> {
            revealed[0] = !revealed[0];
            showRevealed.run();
        });

        final FrameLayout box = new FrameLayout(context);
        box.addView(field, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.WRAP_CONTENT));
        box.addView(eye, new FrameLayout.LayoutParams(dp(context, 48), dp(context, 48),
                Gravity.END | Gravity.CENTER_VERTICAL));
        layout.addView(box, below(context, 0));

        // The second entry, and why OK cannot be pressed while they differ.
        final TextView mismatch = text(context, texts[MISMATCH], 13, error);
        if (repeat != null) {
            final LinearLayout.LayoutParams at = below(context, 0);
            at.topMargin = dp(context, 12);
            layout.addView(repeat, at);
            mismatch.setVisibility(View.GONE);
            mismatch.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
            final LinearLayout.LayoutParams said = below(context, 0);
            said.topMargin = dp(context, 6);
            layout.addView(mismatch, said);
        }

        final Switch remember = new Switch(context);
        if (!texts[REMEMBER].isEmpty()) {
            remember.setText(texts[REMEMBER]);
            remember.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
            remember.setTextColor(primary);
            remember.setMinHeight(dp(context, 48));
            remember.setSwitchPadding(dp(context, 12));
            // The accent when on, as the application's switches.
            final int[][] states = {{android.R.attr.state_checked}, {}};
            remember.setThumbTintList(new ColorStateList(states, new int[] {
                    ACCENT, night ? 0xFFBDBDBD : 0xFFF5F5F5}));
            remember.setTrackTintList(new ColorStateList(states, new int[] {
                    withAlpha(ACCENT, 0.5f), withAlpha(primary, 0.3f)}));
            final LinearLayout.LayoutParams at = below(context, 0);
            at.topMargin = dp(context, 4);
            layout.addView(remember, at);
        }

        final ScrollView scroll = new ScrollView(context);
        scroll.addView(layout);

        builder.setView(scroll)
               .setPositiveButton(texts[OK], (dialog, which) ->
                       answer(request, field, remember.isChecked()))
               .setNegativeButton(texts[CANCEL], (dialog, which) ->
                       answer(request, null, false))
               .setOnCancelListener(dialog -> answer(request, null, false));

        final AlertDialog dialog = builder.create();
        dialog.setCanceledOnTouchOutside(false);
        dialog.getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
        // Resized, not covered, by the keyboard: what does not fit scrolls.
        // (Deprecated for edge-to-edge activities; a floating dialog still
        // takes it.)
        setSoftInputMode(dialog,
                WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
        // Nothing typed is no answer, as on the sheet; a new passphrase is
        // one only once typed the same twice.
        final Runnable checked = () -> {
            final boolean same = repeat == null
                    || TextUtils.equals(field.getText(), repeat.getText());
            if (repeat != null) {
                mismatch.setVisibility(repeat.length() > 0 && !same ? View.VISIBLE : View.GONE);
            }
            final Button ok = dialog.getButton(AlertDialog.BUTTON_POSITIVE);
            if (ok != null) ok.setEnabled(field.length() > 0 && same);
        };
        final Runnable submit = () -> {
            final Button ok = dialog.getButton(AlertDialog.BUTTON_POSITIVE);
            if (ok == null || !ok.isEnabled()) return;
            answer(request, field, remember.isChecked());
            dialog.dismiss();
        };
        // The keyboard's action, or a hardware keyboard's Enter (pressed
        // down, once): on to the second field, else answered.
        field.setOnEditorActionListener((view, action, event) -> {
            if (event != null && event.getAction() != KeyEvent.ACTION_DOWN) return true;
            final boolean enter = event != null && event.getKeyCode() == KeyEvent.KEYCODE_ENTER;
            if (repeat != null && (action == EditorInfo.IME_ACTION_NEXT || enter)) {
                repeat.requestFocus();
            } else if (action == EditorInfo.IME_ACTION_DONE || enter) {
                submit.run();
            }
            return true;
        });
        if (repeat != null) {
            repeat.setOnEditorActionListener((view, action, event) -> {
                if (event != null && event.getAction() != KeyEvent.ACTION_DOWN) return true;
                if (action == EditorInfo.IME_ACTION_DONE
                        || (event != null && event.getKeyCode() == KeyEvent.KEYCODE_ENTER)) {
                    submit.run();
                }
                return true;
            });
        }

        current = dialog;
        currentField = field;
        currentRepeat = repeat;
        currentRequest = request;
        currentActivity = activity;
        currentTexts = texts;
        answered = false;
        dialog.show();

        // The application's accent on both buttons.
        final ColorStateList buttons = new ColorStateList(
                new int[][] {{-android.R.attr.state_enabled}, {}},
                new int[] {withAlpha(ACCENT, 0.38f), ACCENT});
        final Button cancel = dialog.getButton(AlertDialog.BUTTON_NEGATIVE);
        cancel.setTextColor(buttons);
        final Button ok = dialog.getButton(AlertDialog.BUTTON_POSITIVE);
        ok.setTextColor(buttons);
        ok.setTypeface(MEDIUM);
        checked.run();
        final TextWatcher watcher = new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) {}
            @Override public void afterTextChanged(Editable text) {
                checked.run();
                // Hidden again once emptied: a shown passphrase does not
                // outlive what was typed.
                if (field.length() == 0 && (repeat == null || repeat.length() == 0)
                        && revealed[0]) {
                    revealed[0] = false;
                    showRevealed.run();
                }
            }
        };
        field.addTextChangedListener(watcher);
        if (repeat != null) repeat.addTextChangedListener(watcher);

        // Ready to type into, keyboard up.
        field.requestFocus();
        field.post(() -> {
            final InputMethodManager keyboard =
                    activity.getSystemService(InputMethodManager.class);
            if (keyboard != null) keyboard.showSoftInput(field, InputMethodManager.SHOW_IMPLICIT);
        });
    }

    /**
     * A field for a passphrase: hidden as typed, kept out of the keyboard's
     * learning, offered to password managers (as a new password when
     * @p choosing), outlined as the application's fields, with @p endRoom dp
     * free at its end.
     */
    private static EditText secretField(Context context, String hint, int primary,
                                        int secondary, boolean choosing, int endRoom) {
        final EditText field = new EditText(context);
        field.setHint(hint);
        // Single line first: setSingleLine() puts its own transformation in
        // place of the password's, and the passphrase would show as typed.
        field.setSingleLine(true);
        field.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        field.setTransformationMethod(PasswordTransformationMethod.getInstance());
        // A password input type sets a monospace face, for the hint too.
        field.setTypeface(Typeface.DEFAULT);
        field.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
        field.setTextColor(primary);
        field.setHintTextColor(withAlpha(secondary, 0.8f));
        field.setImeOptions(EditorInfo.IME_ACTION_DONE
                | EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);
        field.setAutofillHints(choosing ? AUTOFILL_HINT_NEW_PASSWORD : View.AUTOFILL_HINT_PASSWORD);
        field.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_YES);
        // A thin line, the accent's thicker one while typing into it.
        final StateListDrawable outline = new StateListDrawable();
        outline.addState(new int[] {android.R.attr.state_focused},
                outlined(context, ACCENT, 2));
        outline.addState(new int[] {}, outlined(context, withAlpha(secondary, 0.6f), 1));
        field.setBackground(outline);
        field.setMinHeight(dp(context, 52));
        field.setPadding(dp(context, 16), 0, dp(context, endRoom), 0);
        return field;
    }

    /** Show @p field's text or hide it again, the cursor where it was. */
    private static void reveal(EditText field, boolean shown) {
        final int at = field.getSelectionEnd();
        field.setTransformationMethod(shown ? null : PasswordTransformationMethod.getInstance());
        field.setSelection(Math.max(0, Math.min(at, field.length())));
    }

    @SuppressWarnings("deprecation")
    private static void setSoftInputMode(AlertDialog dialog, int mode) {
        dialog.getWindow().setSoftInputMode(
                mode | WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
    }

    /**
     * The key the passphrase unlocks, as a row of the application's key
     * lists show it where there is little room (KeyChoiceFace.qml, stacked):
     * its initials on a circle, its name, its address, and the key ID's last
     * eight digits. Nothing is cut short but a very long name or address.
     */
    private static View keyRow(Context context, String[] texts, int primary, int secondary) {
        final String name = texts[KEY_NAME];
        final String email = texts[KEY_EMAIL];
        final String id = texts[KEY_ID];
        // Wording.keyTitle(): the name, else the address, else the key ID.
        final String title = !name.isEmpty() ? name : !email.isEmpty() ? email : id;
        final String address = !name.isEmpty() ? email : "";
        final String shortId = id.length() > 8 ? id.substring(id.length() - 8) : id;

        final LinearLayout row = new LinearLayout(context);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.TOP);

        // KeyAvatar.qml: the initials on the accent's tint.
        final TextView avatar = text(context, initials(title), 16, ACCENT);
        avatar.setTypeface(MEDIUM);
        avatar.setGravity(Gravity.CENTER);
        final GradientDrawable circle = new GradientDrawable();
        circle.setShape(GradientDrawable.OVAL);
        circle.setColor(withAlpha(ACCENT, 0.18f));
        avatar.setBackground(circle);
        avatar.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        final LinearLayout.LayoutParams avatarAt =
                new LinearLayout.LayoutParams(dp(context, 40), dp(context, 40));
        avatarAt.setMarginEnd(dp(context, 16));
        avatarAt.topMargin = dp(context, 2);
        row.addView(avatar, avatarAt);

        final LinearLayout lines = new LinearLayout(context);
        lines.setOrientation(LinearLayout.VERTICAL);
        final TextView heading = text(context, title, 16, primary);
        heading.setSingleLine(true);
        heading.setEllipsize(TextUtils.TruncateAt.END);
        lines.addView(heading);

        if (!address.isEmpty()) {
            final TextView mail = text(context, address, 14, secondary);
            mail.setSingleLine(true);
            mail.setEllipsize(TextUtils.TruncateAt.MIDDLE);
            lines.addView(mail);
        }
        if (!id.isEmpty() && !title.equals(id)) {
            final TextView keyId = text(context, shortId, 12, secondary);
            keyId.setTypeface(Typeface.MONOSPACE);
            lines.addView(keyId);
        }
        row.addView(lines, new LinearLayout.LayoutParams(
                0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));

        // Read out as one: the key, not its parts one by one.
        row.setFocusable(true);
        row.setScreenReaderFocusable(true);
        return row;
    }

    /** KeyAvatar.qml's initials: the first letters of the first two words. */
    private static String initials(String text) {
        final String[] words = text.trim().split("[\\s@._-]+");
        final StringBuilder out = new StringBuilder();
        for (String word : words) {
            if (word.isEmpty()) continue;
            out.appendCodePoint(word.codePointAt(0));
            if (out.codePointCount(0, out.length()) == 2) break;
        }
        return out.length() == 0 ? "?" : out.toString().toUpperCase(Locale.ROOT);
    }

    /** Hand the answer over once, with the field's text as UTF-8. */
    private static void answer(int request, EditText field, boolean remember) {
        if (answered || request != currentRequest) return;
        answered = true;
        byte[] secret = null;
        if (field != null) {
            final Editable text = field.getText();
            final ByteBuffer encoded = StandardCharsets.UTF_8.encode(CharBuffer.wrap(text));
            secret = new byte[encoded.remaining()];
            encoded.get(secret);
            if (encoded.hasArray()) Arrays.fill(encoded.array(), (byte) 0);
            text.clear();
        }
        if (currentRepeat != null) currentRepeat.getText().clear();
        current = null;
        currentField = null;
        currentRepeat = null;
        currentActivity = null;
        currentTexts = null;
        try {
            onSecretPromptAnswered(request, secret, remember);
        } finally {
            if (secret != null) Arrays.fill(secret, (byte) 0);
        }
    }

    private static TextView text(Context context, String value, int sp, int color) {
        final TextView view = new TextView(context);
        view.setText(value);
        view.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        view.setTextColor(color);
        return view;
    }

    /** Full width, with @p gap dp under it. */
    private static LinearLayout.LayoutParams below(Context context, int gap) {
        final LinearLayout.LayoutParams at = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        at.bottomMargin = dp(context, gap);
        return at;
    }

    private static GradientDrawable rounded(Context context, int color, int radius) {
        final GradientDrawable shape = new GradientDrawable();
        shape.setColor(color);
        shape.setCornerRadius(dp(context, radius));
        return shape;
    }

    private static GradientDrawable outlined(Context context, int color, int width) {
        final GradientDrawable shape = rounded(context, 0, 8);
        shape.setStroke(dp(context, width), color);
        return shape;
    }

    private static int withAlpha(int color, float alpha) {
        return (Math.round(Color.alpha(color) * alpha) << 24) | (color & 0x00FFFFFF);
    }

    private static int drawable(Context context, String name) {
        return context.getResources().getIdentifier(name, "drawable", context.getPackageName());
    }

    private static int dp(Context context, int value) {
        return Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value,
                context.getResources().getDisplayMetrics()));
    }

    private static int themeColor(Context context, int attribute, int fallback) {
        final TypedArray values = context.obtainStyledAttributes(new int[] {attribute});
        try {
            return values.getColor(0, fallback);
        } finally {
            values.recycle();
        }
    }

    private static Drawable themeDrawable(Context context, int attribute) {
        final TypedArray values = context.obtainStyledAttributes(new int[] {attribute});
        try {
            return values.getDrawable(0);
        } finally {
            values.recycle();
        }
    }
}
