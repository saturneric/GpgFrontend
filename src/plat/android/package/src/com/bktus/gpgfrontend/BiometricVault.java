// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

import android.app.Activity;
import android.content.Context;
import android.hardware.biometrics.BiometricManager;
import android.hardware.biometrics.BiometricPrompt;
import android.os.Build;
import android.os.CancellationSignal;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyPermanentlyInvalidatedException;
import android.security.keystore.KeyProperties;
import android.util.Log;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.Key;
import java.security.KeyStore;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Enumeration;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/**
 * Secrets opened with biometrics (PlatformBiometric.h).
 *
 * Each entry is an AES-GCM key in the Keystore that works only right after a
 * strong biometric check and is invalidated when the enrolled biometrics
 * change, and the secret sealed with it under the no-backup directory. Sealing
 * asks for the check as well, so turning biometric unlock on is confirmed.
 * Android 11 and later: below it a key cannot be bound to strong biometrics
 * alone, and the feature is not offered.
 */
public final class BiometricVault {
    /** Statuses in BiometricStatus's order. */
    static final int OK = 0;
    static final int CANCELLED = 1;
    static final int USE_FALLBACK = 2;
    static final int INVALIDATED = 3;
    static final int ABSENT = 4;
    static final int UNAVAILABLE = 5;

    private static final String TAG = "GpgFrontend";
    private static final String KEYSTORE = "AndroidKeyStore";
    private static final String TRANSFORMATION = "AES/GCM/NoPadding";
    private static final String DIRECTORY = "biometric_vault";
    private static final String ALIAS_PREFIX = "gf.bio.";
    private static final byte FORMAT_VERSION = 1;
    private static final int IV_LENGTH = 12;
    private static final int TAG_BITS = 128;

    /** The check on screen; null when none is. */
    private static CancellationSignal checking;

    private BiometricVault() {}

    /** The outcome of @p request; @p secret only for an opened entry. */
    private static native void onBiometricResult(int request, int status, byte[] secret);

    public static boolean available(Context context) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) return false;
        final BiometricManager manager = context.getSystemService(BiometricManager.class);
        return manager != null
                && manager.canAuthenticate(BiometricManager.Authenticators.BIOMETRIC_STRONG)
                        == BiometricManager.BIOMETRIC_SUCCESS;
    }

    public static boolean has(Context context, String name) {
        try {
            final String entry = entryName(name);
            return blobFile(context, entry).isFile()
                    && keyStore().containsAlias(ALIAS_PREFIX + entry);
        } catch (Exception e) {
            return false;
        }
    }

    public static int count(Context context) {
        final String[] names = directory(context).list();
        if (names == null) return 0;
        int count = 0;
        for (final String name : names) {
            if (!name.endsWith(".tmp")) ++count;
        }
        return count;
    }

    public static void forget(Context context, String name) {
        forgetEntry(context, entryName(name));
    }

    public static void forgetAll(Context context) {
        final String[] names = directory(context).list();
        if (names != null) {
            for (final String name : names) new File(directory(context), name).delete();
        }
        try {
            final KeyStore store = keyStore();
            final Enumeration<String> aliases = store.aliases();
            while (aliases.hasMoreElements()) {
                final String alias = aliases.nextElement();
                if (alias.startsWith(ALIAS_PREFIX)) store.deleteEntry(alias);
            }
        } catch (Exception e) {
            Log.w(TAG, "biometric vault: cannot clear the keystore: " + e);
        }
    }

    /** Take the check on screen away; its request gets no answer. */
    public static void cancel(Activity activity) {
        activity.runOnUiThread(() -> {
            if (checking != null) {
                final CancellationSignal signal = checking;
                checking = null;
                signal.cancel();
            }
        });
    }

    /**
     * Seal @p secret as @p name once a check confirms it. texts: title,
     * subtitle, the button that turns the check down. @p secret is zeroed
     * when this ends, however it ends.
     */
    public static void seal(Activity activity, int request, String name, byte[] secret,
                            String[] texts) {
        final byte[] copy = secret.clone();
        activity.runOnUiThread(() -> {
            if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
                Arrays.fill(copy, (byte) 0);
                answer(request, UNAVAILABLE, null);
                return;
            }
            final String entry = entryName(name);
            final Cipher cipher;
            try {
                // A new key every time: whatever this entry held is replaced.
                forgetEntry(activity, entry);
                cipher = Cipher.getInstance(TRANSFORMATION);
                cipher.init(Cipher.ENCRYPT_MODE, createKey(ALIAS_PREFIX + entry));
            } catch (Exception e) {
                Arrays.fill(copy, (byte) 0);
                Log.w(TAG, "biometric vault: cannot prepare a seal: " + e);
                answer(request, UNAVAILABLE, null);
                return;
            }
            check(activity, request, cipher, texts, new Unlocked() {
                @Override public void run(Cipher unlocked) throws Exception {
                    byte[] ciphertext = null;
                    byte[] blob = null;
                    try {
                        unlocked.updateAAD(entry.getBytes(StandardCharsets.UTF_8));
                        ciphertext = unlocked.doFinal(copy);
                        final byte[] iv = unlocked.getIV();
                        if (iv == null || iv.length != IV_LENGTH) {
                            throw new IllegalStateException("unexpected GCM nonce length");
                        }
                        blob = new byte[1 + IV_LENGTH + ciphertext.length];
                        blob[0] = FORMAT_VERSION;
                        System.arraycopy(iv, 0, blob, 1, IV_LENGTH);
                        System.arraycopy(ciphertext, 0, blob, 1 + IV_LENGTH, ciphertext.length);
                        writeBlob(activity, entry, blob);
                        answer(request, OK, null);
                    } finally {
                        if (ciphertext != null) Arrays.fill(ciphertext, (byte) 0);
                        if (blob != null) Arrays.fill(blob, (byte) 0);
                    }
                }

                @Override public void done() { Arrays.fill(copy, (byte) 0); }
            });
        });
    }

    /** Open the entry @p name once a check allows it. texts as for seal(). */
    public static void open(Activity activity, int request, String name, String[] texts) {
        activity.runOnUiThread(() -> {
            if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
                answer(request, UNAVAILABLE, null);
                return;
            }
            final String entry = entryName(name);
            final byte[] blob;
            final Cipher cipher;
            try {
                blob = readBlob(activity, entry);
                final Key key = keyStore().getKey(ALIAS_PREFIX + entry, null);
                if (blob == null || !(key instanceof SecretKey)) {
                    answer(request, ABSENT, null);
                    return;
                }
                if (blob.length < 1 + IV_LENGTH + TAG_BITS / 8 || blob[0] != FORMAT_VERSION) {
                    forgetEntry(activity, entry);
                    answer(request, ABSENT, null);
                    return;
                }
                cipher = Cipher.getInstance(TRANSFORMATION);
                cipher.init(Cipher.DECRYPT_MODE, key,
                        new GCMParameterSpec(TAG_BITS, blob, 1, IV_LENGTH));
            } catch (KeyPermanentlyInvalidatedException e) {
                forgetEntry(activity, entry);
                answer(request, INVALIDATED, null);
                return;
            } catch (Exception e) {
                Log.w(TAG, "biometric vault: cannot prepare an open: " + e);
                answer(request, UNAVAILABLE, null);
                return;
            }
            check(activity, request, cipher, texts, new Unlocked() {
                @Override public void run(Cipher unlocked) throws Exception {
                    byte[] plain = null;
                    try {
                        unlocked.updateAAD(entry.getBytes(StandardCharsets.UTF_8));
                        plain = unlocked.doFinal(blob, 1 + IV_LENGTH,
                                blob.length - 1 - IV_LENGTH);
                        answer(request, OK, plain);
                    } finally {
                        if (plain != null) Arrays.fill(plain, (byte) 0);
                    }
                }

                @Override public void done() { Arrays.fill(blob, (byte) 0); }
            });
        });
    }

    /** What a check that passed goes on to do with the unlocked cipher. */
    private interface Unlocked {
        void run(Cipher unlocked) throws Exception;

        /** Always last, whatever the check came to. */
        void done();
    }

    private static void check(Activity activity, int request, Cipher cipher, String[] texts,
                              Unlocked then) {
        if (checking != null) checking.cancel();
        final CancellationSignal signal = new CancellationSignal();
        checking = signal;

        final BiometricPrompt.Builder builder = new BiometricPrompt.Builder(activity)
                .setTitle(texts[0])
                .setAllowedAuthenticators(BiometricManager.Authenticators.BIOMETRIC_STRONG)
                .setConfirmationRequired(false)
                .setNegativeButton(texts[2], activity.getMainExecutor(), (dialog, which) -> {
                    if (checking == signal) checking = null;
                    then.done();
                    answer(request, USE_FALLBACK, null);
                });
        if (!texts[1].isEmpty()) builder.setSubtitle(texts[1]);

        builder.build().authenticate(new BiometricPrompt.CryptoObject(cipher), signal,
                activity.getMainExecutor(), new BiometricPrompt.AuthenticationCallback() {
                    @Override
                    public void onAuthenticationSucceeded(
                            BiometricPrompt.AuthenticationResult result) {
                        if (checking == signal) checking = null;
                        try {
                            then.run(result.getCryptoObject().getCipher());
                        } catch (KeyPermanentlyInvalidatedException e) {
                            answer(request, INVALIDATED, null);
                        } catch (Exception e) {
                            Log.w(TAG, "biometric vault: " + e);
                            answer(request, UNAVAILABLE, null);
                        } finally {
                            then.done();
                        }
                    }

                    @Override
                    public void onAuthenticationError(int code, CharSequence message) {
                        final boolean takenAway = checking != signal;
                        if (checking == signal) checking = null;
                        then.done();
                        // Taken away by cancel(): nobody waits for an answer.
                        if (takenAway && code == BiometricPrompt.BIOMETRIC_ERROR_CANCELED) {
                            return;
                        }
                        // Only the person turns it down. The system also
                        // cancels a check, when the application leaves the
                        // screen: the secret is then asked another way.
                        answer(request, code == BiometricPrompt.BIOMETRIC_ERROR_USER_CANCELED
                                ? CANCELLED : UNAVAILABLE, null);
                    }
                });
    }

    private static void answer(int request, int status, byte[] secret) {
        try {
            onBiometricResult(request, status, secret);
        } catch (UnsatisfiedLinkError notYet) {
            // No native side to tell: nobody is waiting.
        }
    }

    private static SecretKey createKey(String alias) throws Exception {
        final KeyGenParameterSpec spec = new KeyGenParameterSpec.Builder(alias,
                KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .setRandomizedEncryptionRequired(true)
                .setUserAuthenticationRequired(true)
                .setUserAuthenticationParameters(0, KeyProperties.AUTH_BIOMETRIC_STRONG)
                .setInvalidatedByBiometricEnrollment(true)
                .build();
        final KeyGenerator generator =
                KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, KEYSTORE);
        generator.init(spec);
        return generator.generateKey();
    }

    private static void forgetEntry(Context context, String entry) {
        blobFile(context, entry).delete();
        try {
            final KeyStore store = keyStore();
            if (store.containsAlias(ALIAS_PREFIX + entry)) {
                store.deleteEntry(ALIAS_PREFIX + entry);
            }
        } catch (Exception e) {
            Log.w(TAG, "biometric vault: cannot delete a key: " + e);
        }
    }

    private static KeyStore keyStore() throws Exception {
        final KeyStore store = KeyStore.getInstance(KEYSTORE);
        store.load(null);
        return store;
    }

    /** One name per entry, safe as a file name and a key alias. */
    private static String entryName(String name) {
        try {
            final byte[] digest = MessageDigest.getInstance("SHA-256")
                    .digest(name.getBytes(StandardCharsets.UTF_8));
            final StringBuilder hex = new StringBuilder(digest.length * 2);
            for (final byte b : digest) hex.append(String.format("%02x", b));
            return hex.toString();
        } catch (Exception e) {
            // Every Android release has SHA-256; without it nothing here works.
            throw new IllegalStateException(e);
        }
    }

    private static File directory(Context context) {
        return new File(context.getNoBackupFilesDir(), DIRECTORY);
    }

    private static File blobFile(Context context, String entry) {
        return new File(directory(context), entry);
    }

    private static byte[] readBlob(Context context, String entry) throws IOException {
        final File file = blobFile(context, entry);
        if (!file.isFile()) return null;
        final long length = file.length();
        if (length > 64 * 1024) throw new IOException("sealed secret is too large");
        final byte[] bytes = new byte[(int) length];
        try (FileInputStream in = new FileInputStream(file)) {
            int read = 0;
            while (read < bytes.length) {
                final int n = in.read(bytes, read, bytes.length - read);
                if (n < 0) throw new IOException("sealed secret was truncated");
                read += n;
            }
        }
        return bytes;
    }

    /** Replace the blob in one step: written beside it, synced, renamed over it. */
    private static void writeBlob(Context context, String entry, byte[] blob)
            throws IOException {
        final File target = blobFile(context, entry);
        final File parent = target.getParentFile();
        if (parent != null && !parent.isDirectory() && !parent.mkdirs()) {
            throw new IOException("cannot create " + DIRECTORY);
        }
        final File temporary = new File(parent, entry + ".tmp");
        try (FileOutputStream out = new FileOutputStream(temporary)) {
            out.write(blob);
            out.getFD().sync();
        }
        if (!temporary.renameTo(target)) {
            temporary.delete();
            throw new IOException("cannot replace the sealed secret");
        }
    }
}
