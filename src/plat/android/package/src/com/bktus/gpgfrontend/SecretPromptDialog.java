// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.res.Configuration;
import android.content.res.TypedArray;
import android.graphics.Typeface;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
import android.text.method.PasswordTransformationMethod;
import android.util.TypedValue;
import android.view.View;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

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
    private static final int MESSAGE = 1;
    private static final int ERROR = 2;
    private static final int LABEL = 3;
    private static final int SHOW = 4;
    private static final int OK = 5;
    private static final int CANCEL = 6;
    private static final int REMEMBER = 7;

    private static AlertDialog current;
    private static EditText currentField;
    private static int currentRequest;
    private static boolean answered;

    private SecretPromptDialog() {}

    /** The answer to @p request: the UTF-8 secret, or null when cancelled. */
    private static native void onSecretPromptAnswered(int request, byte[] secret,
                                                      boolean remember);

    public static void show(Activity activity, int request, String[] texts) {
        activity.runOnUiThread(() -> {
            dismissNow();
            build(activity, request, texts);
        });
    }

    /** Empty the field: what was typed does not outlive a trip away. */
    public static void clear(Activity activity) {
        activity.runOnUiThread(() -> {
            if (currentField != null) currentField.getText().clear();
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
        current.dismiss();
        current = null;
        currentField = null;
    }

    private static void build(Activity activity, int request, String[] texts) {
        final boolean night = (activity.getResources().getConfiguration().uiMode
                & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
        final AlertDialog.Builder builder = new AlertDialog.Builder(activity, night
                ? android.R.style.Theme_DeviceDefault_Dialog_Alert
                : android.R.style.Theme_DeviceDefault_Light_Dialog_Alert);

        final android.content.Context context = builder.getContext();
        final int pad = dp(context, 24);
        final LinearLayout layout = new LinearLayout(context);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(pad, dp(context, 8), pad, 0);

        if (!texts[MESSAGE].isEmpty()) {
            final TextView message = new TextView(context);
            message.setText(texts[MESSAGE]);
            layout.addView(message);
        }
        if (!texts[ERROR].isEmpty()) {
            final TextView error = new TextView(context);
            error.setText(texts[ERROR]);
            error.setTextColor(errorColor(context));
            error.setPadding(0, dp(context, 8), 0, 0);
            layout.addView(error);
        }

        final EditText field = new EditText(context);
        field.setHint(texts[LABEL]);
        // Single line first: setSingleLine() puts its own transformation in
        // place of the password's, and the passphrase would show as typed.
        field.setSingleLine(true);
        field.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        field.setTransformationMethod(PasswordTransformationMethod.getInstance());
        // A password input type sets a monospace face, for the hint too.
        field.setTypeface(Typeface.DEFAULT);
        field.setImeOptions(EditorInfo.IME_ACTION_DONE
                | EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);
        field.setAutofillHints(View.AUTOFILL_HINT_PASSWORD);
        field.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_YES);
        layout.addView(field);

        final CheckBox show = new CheckBox(context);
        show.setText(texts[SHOW]);
        // Shown by its transformation alone: the keyboard keeps treating the
        // field as a password's (no suggestions, no learning).
        show.setOnCheckedChangeListener((button, checked) -> {
            final int at = field.getSelectionEnd();
            field.setTransformationMethod(
                    checked ? null : PasswordTransformationMethod.getInstance());
            field.setSelection(Math.max(0, Math.min(at, field.length())));
        });
        layout.addView(show);

        final CheckBox remember = new CheckBox(context);
        if (!texts[REMEMBER].isEmpty()) {
            remember.setText(texts[REMEMBER]);
            layout.addView(remember);
        }

        builder.setTitle(texts[TITLE])
               .setView(layout)
               .setPositiveButton(texts[OK], (dialog, which) ->
                       answer(request, field, remember.isChecked()))
               .setNegativeButton(texts[CANCEL], (dialog, which) ->
                       answer(request, null, false))
               .setOnCancelListener(dialog -> answer(request, null, false));

        final AlertDialog dialog = builder.create();
        dialog.setCanceledOnTouchOutside(false);
        dialog.getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
        dialog.getWindow().setSoftInputMode(
                WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
        field.setOnEditorActionListener((view, action, event) -> {
            if (action != EditorInfo.IME_ACTION_DONE || field.length() == 0) return true;
            answer(request, field, remember.isChecked());
            dialog.dismiss();
            return true;
        });

        current = dialog;
        currentField = field;
        currentRequest = request;
        answered = false;
        dialog.show();

        // Nothing typed is no answer, as on the sheet.
        final Button ok = dialog.getButton(AlertDialog.BUTTON_POSITIVE);
        ok.setEnabled(false);
        field.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) {}
            @Override public void afterTextChanged(Editable text) {
                ok.setEnabled(text.length() > 0);
            }
        });

        // Ready to type into, keyboard up.
        field.requestFocus();
        field.post(() -> {
            final InputMethodManager keyboard =
                    activity.getSystemService(InputMethodManager.class);
            if (keyboard != null) keyboard.showSoftInput(field, InputMethodManager.SHOW_IMPLICIT);
        });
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
        current = null;
        currentField = null;
        try {
            onSecretPromptAnswered(request, secret, remember);
        } finally {
            if (secret != null) Arrays.fill(secret, (byte) 0);
        }
    }

    private static int dp(android.content.Context context, int value) {
        return Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value,
                context.getResources().getDisplayMetrics()));
    }

    private static int errorColor(android.content.Context context) {
        final TypedArray values =
                context.obtainStyledAttributes(new int[] {android.R.attr.colorError});
        try {
            return values.getColor(0, 0xFFB3261E);
        } finally {
            values.recycle();
        }
    }
}
