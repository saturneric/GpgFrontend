// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

import android.app.PendingIntent;
import android.app.Service;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.content.pm.SigningInfo;
import android.os.Binder;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.Parcel;
import android.os.ParcelFileDescriptor;
import android.os.Parcelable;
import android.util.Log;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicInteger;

import org.openintents.openpgp.OpenPgpDecryptionResult;
import org.openintents.openpgp.OpenPgpError;
import org.openintents.openpgp.OpenPgpMetadata;
import org.openintents.openpgp.OpenPgpSignatureResult;

/**
 * GpgFrontend as the OpenPGP provider of mail applications: the OpenPGP API
 * of OpenKeychain (org.openintents.openpgp.IOpenPgpService2), which
 * Thunderbird for Android, K-9 Mail and FairEmail bind to.
 *
 * Runs in the application's own process: Qt runs no service beside its
 * activity, and the profile is open in one process only. The native side
 * serves calls (setServing()) once GpgFrontend has started and opened its
 * profile; until then a call is answered with the interaction that opens
 * GpgFrontend (OpenPgpApiActivity), and the caller asks again.
 *
 * The binder is written out by hand to the interface's transaction layout:
 * createOutputPipe is the first transaction, execute the second, and each
 * parcelable travels behind an int saying whether it is there.
 */
public final class OpenPgpApiService extends Service {
    private static final String TAG = "GpgFrontend";

    static final String DESCRIPTOR = "org.openintents.openpgp.IOpenPgpService2";
    private static final int TRANSACTION_CREATE_OUTPUT_PIPE = IBinder.FIRST_CALL_TRANSACTION;
    private static final int TRANSACTION_EXECUTE = IBinder.FIRST_CALL_TRANSACTION + 1;

    /** The API versions understood: 7 through 12 (Autocrypt). */
    private static final int MIN_API_VERSION = 7;
    private static final int MAX_API_VERSION = 12;

    /** The largest input read, in bytes: it is held in memory whole. */
    private static final int MAX_INPUT = 128 * 1024 * 1024;

    static final String EXTRA_API_VERSION = "api_version";
    static final String EXTRA_USER_IDS = "user_ids";
    static final String EXTRA_KEY_IDS = "key_ids";
    static final String EXTRA_KEY_IDS_SELECTED = "key_ids_selected";
    static final String EXTRA_SIGN_KEY_ID = "sign_key_id";
    static final String EXTRA_PRESELECT_KEY_ID = "preselect_key_id";
    static final String EXTRA_USER_ID = "user_id";
    static final String EXTRA_KEY_ID = "key_id";
    static final String EXTRA_REQUEST_ASCII_ARMOR = "ascii_armor";
    static final String EXTRA_ORIGINAL_FILENAME = "original_filename";
    static final String EXTRA_OPPORTUNISTIC_ENCRYPTION = "opportunistic";
    static final String EXTRA_MINIMIZE = "minimize";
    static final String EXTRA_MINIMIZE_USER_ID = "minimize_user_id";
    static final String EXTRA_DETACHED_SIGNATURE = "detached_signature";
    static final String EXTRA_SENDER_ADDRESS = "sender_address";
    static final String EXTRA_PASSPHRASE = "passphrase";
    static final String EXTRA_PROGRESS_MESSENGER = "progress_messenger";

    static final String RESULT_CODE = "result_code";
    static final String RESULT_ERROR = "error";
    static final String RESULT_INTENT = "intent";
    static final String RESULT_SIGN_KEY_ID = "sign_key_id";
    static final String RESULT_PRIMARY_USER_ID = "primary_user_id";
    static final String RESULT_KEY_CREATION_TIME = "key_creation_time";
    static final String RESULT_KEY_IDS = "key_ids";
    static final String RESULT_DETACHED_SIGNATURE = "detached_signature";
    static final String RESULT_SIGNATURE_MICALG = "signature_micalg";
    static final String RESULT_SIGNATURE = "signature";
    static final String RESULT_DECRYPTION = "decryption";
    static final String RESULT_METADATA = "metadata";
    static final String RESULT_AUTOCRYPT_STATUS = "autocrypt_status";
    static final String RESULT_KEYS_CONFIRMED = "keys_confirmed";

    static final int RESULT_CODE_ERROR = 0;
    static final int RESULT_CODE_SUCCESS = 1;
    static final int RESULT_CODE_USER_INTERACTION_REQUIRED = 2;

    /** What the person is asked (OpenPgpApiInteraction in PlatformOpenPgpApi.h). */
    static final int INTERACTION_START = 1;
    static final int INTERACTION_ALLOW = 2;
    static final int INTERACTION_CHOOSE_SIGN_KEY = 3;
    static final int INTERACTION_CHOOSE_KEYS = 4;
    static final int INTERACTION_UNLOCK = 5;

    private static final Object lock = new Object();
    private static volatile boolean serving;
    private static final List<Runnable> whenServing = new ArrayList<>();
    private static final AtomicInteger requests = new AtomicInteger();

    /** Write ends of the callers' output pipes, by (caller's pid, pipe id). */
    private final Map<Long, ParcelFileDescriptor> outputs = new HashMap<>();

    /** Serve @p call: read its fields, write the reply into it. */
    static native void nativeExecute(OpenPgpApiCall call);

    /** Whether the native side serves calls; set by it. */
    static void setServing(boolean on) {
        final List<Runnable> waiting;
        synchronized (lock) {
            serving = on;
            if (!on) return;
            waiting = new ArrayList<>(whenServing);
            whenServing.clear();
        }
        final Handler main = new Handler(Looper.getMainLooper());
        for (Runnable run : waiting) main.post(run);
    }

    static boolean isServing() { return serving; }

    /** Run @p run on the main thread once calls are served: now if they are. */
    static void whenServing(Runnable run) {
        synchronized (lock) {
            if (!serving) {
                whenServing.add(run);
                return;
            }
        }
        new Handler(Looper.getMainLooper()).post(run);
    }

    /** Forget @p run, if it still waits. */
    static void forgetWhenServing(Runnable run) {
        synchronized (lock) {
            whenServing.remove(run);
        }
    }

    private final Binder binder = new Binder() {
        @Override
        protected boolean onTransact(int code, Parcel data, Parcel reply, int flags)
                throws android.os.RemoteException {
            switch (code) {
                case INTERFACE_TRANSACTION:
                    reply.writeString(DESCRIPTOR);
                    return true;
                case TRANSACTION_CREATE_OUTPUT_PIPE: {
                    data.enforceInterface(DESCRIPTOR);
                    final ParcelFileDescriptor read = createOutputPipe(data.readInt());
                    reply.writeNoException();
                    writeTyped(reply, read);
                    return true;
                }
                case TRANSACTION_EXECUTE: {
                    data.enforceInterface(DESCRIPTOR);
                    final Intent request =
                            data.readInt() != 0 ? Intent.CREATOR.createFromParcel(data) : null;
                    final ParcelFileDescriptor input = data.readInt() != 0
                            ? ParcelFileDescriptor.CREATOR.createFromParcel(data) : null;
                    final int pipeId = data.readInt();
                    final Intent result = execute(request, input, pipeId);
                    reply.writeNoException();
                    writeTyped(reply, result);
                    return true;
                }
                default:
                    return super.onTransact(code, data, reply, flags);
            }
        }
    };

    @Override
    public IBinder onBind(Intent intent) {
        return binder;
    }

    private static void writeTyped(Parcel reply, Parcelable value) {
        if (value == null) {
            reply.writeInt(0);
            return;
        }
        reply.writeInt(1);
        value.writeToParcel(reply, Parcelable.PARCELABLE_WRITE_RETURN_VALUE);
    }

    private static long pipeKey(int pipeId) {
        return ((long) Binder.getCallingPid() << 32) | (pipeId & 0xFFFFFFFFL);
    }

    private ParcelFileDescriptor createOutputPipe(int pipeId) {
        try {
            final ParcelFileDescriptor[] pipe = ParcelFileDescriptor.createPipe();
            final ParcelFileDescriptor earlier;
            synchronized (outputs) {
                earlier = outputs.put(pipeKey(pipeId), pipe[1]);
            }
            close(earlier);
            return pipe[0];
        } catch (IOException e) {
            Log.w(TAG, "OpenPGP API: no output pipe", e);
            return null;
        }
    }

    private Intent execute(Intent data, ParcelFileDescriptor input, int pipeId) {
        final ParcelFileDescriptor output;
        synchronized (outputs) {
            output = pipeId != 0 ? outputs.remove(pipeKey(pipeId)) : null;
        }
        try {
            return serve(data, input, output);
        } catch (RuntimeException e) {
            Log.e(TAG, "OpenPGP API: call failed", e);
            return error(OpenPgpError.GENERIC_ERROR, "Internal error");
        } finally {
            close(input);
            close(output);
        }
    }

    private Intent serve(Intent data, ParcelFileDescriptor input,
                         ParcelFileDescriptor output) {
        if (data == null) return error(OpenPgpError.GENERIC_ERROR, "No request");
        // The extras hold the API's parcelables: read with this class loader,
        // which has them (org.openintents.openpgp).
        data.setExtrasClassLoader(getClassLoader());

        final int version = data.getIntExtra(EXTRA_API_VERSION, -1);
        if (version < MIN_API_VERSION || version > MAX_API_VERSION) {
            return error(OpenPgpError.INCOMPATIBLE_API_VERSIONS,
                         "Unsupported API version " + version);
        }
        final Caller caller = identifyCaller();
        if (caller == null) return error(OpenPgpError.GENERIC_ERROR, "Unknown caller");

        if (!serving) {
            final OpenPgpApiCall start = new OpenPgpApiCall();
            start.interaction = INTERACTION_START;
            return interaction(data, start, caller);
        }

        final OpenPgpApiCall call = read(data, caller);
        try {
            if (input != null) {
                call.input = readAll(input);
                if (call.input == null) {
                    return error(OpenPgpError.GENERIC_ERROR, "Input too large or unreadable");
                }
            }
            call.hasOutput = output != null;
            nativeExecute(call);
            if (call.resultCode == RESULT_CODE_SUCCESS && output != null
                    && call.output != null && !write(output, call.output)) {
                return error(OpenPgpError.GENERIC_ERROR, "Output not written");
            }
            return reply(data, call, caller);
        } finally {
            call.wipe();
        }
    }

    /** The calling application, by the uid the binder call came from. */
    static final class Caller {
        String pkg;
        String label;
        String cert;
    }

    private Caller identifyCaller() {
        return identifyCaller(getPackageManager());
    }

    /** The application of the binder call being served; null if unknown. */
    static Caller identifyCaller(PackageManager pm) {
        final String[] packages = pm.getPackagesForUid(Binder.getCallingUid());
        if (packages == null || packages.length == 0) return null;
        final Caller caller = new Caller();
        caller.pkg = packages[0];
        try {
            final ApplicationInfo app = pm.getApplicationInfo(caller.pkg, 0);
            caller.label = pm.getApplicationLabel(app).toString();
            final PackageInfo info =
                    pm.getPackageInfo(caller.pkg, PackageManager.GET_SIGNING_CERTIFICATES);
            final SigningInfo signing = info.signingInfo;
            if (signing == null) return null;
            final Signature[] signers = signing.hasMultipleSigners()
                    ? signing.getApkContentsSigners()
                    : signing.getSigningCertificateHistory();
            if (signers == null || signers.length == 0) return null;
            // The current certificate: the last of a rotation's history.
            final Signature current =
                    signing.hasMultipleSigners() ? signers[0] : signers[signers.length - 1];
            caller.cert = hex(MessageDigest.getInstance("SHA-256").digest(current.toByteArray()));
        } catch (PackageManager.NameNotFoundException | NoSuchAlgorithmException e) {
            Log.w(TAG, "OpenPGP API: caller not identified", e);
            return null;
        }
        return caller;
    }

    private static String hex(byte[] bytes) {
        final StringBuilder out = new StringBuilder(bytes.length * 2);
        for (byte b : bytes) out.append(String.format("%02X", b));
        return out.toString();
    }

    private static OpenPgpApiCall read(Intent data, Caller caller) {
        final OpenPgpApiCall call = new OpenPgpApiCall();
        call.action = data.getAction();
        call.caller = caller.pkg;
        call.callerLabel = caller.label;
        call.callerCert = caller.cert;
        call.userIds = data.getStringArrayExtra(EXTRA_USER_IDS);
        call.keyIds = data.getLongArrayExtra(EXTRA_KEY_IDS);
        call.keyIdsSelected = data.getLongArrayExtra(EXTRA_KEY_IDS_SELECTED);
        call.hasSignKeyId = data.hasExtra(EXTRA_SIGN_KEY_ID);
        call.signKeyId = data.getLongExtra(EXTRA_SIGN_KEY_ID, 0);
        call.hasPreselectKeyId = data.hasExtra(EXTRA_PRESELECT_KEY_ID);
        call.preselectKeyId = data.getLongExtra(EXTRA_PRESELECT_KEY_ID, 0);
        call.userId = data.getStringExtra(EXTRA_USER_ID);
        call.hasKeyId = data.hasExtra(EXTRA_KEY_ID);
        call.keyId = data.getLongExtra(EXTRA_KEY_ID, 0);
        if (data.hasExtra(EXTRA_REQUEST_ASCII_ARMOR)) {
            call.armor = data.getBooleanExtra(EXTRA_REQUEST_ASCII_ARMOR, false) ? 1 : 0;
        }
        call.originalFilename = data.getStringExtra(EXTRA_ORIGINAL_FILENAME);
        call.opportunistic = data.getBooleanExtra(EXTRA_OPPORTUNISTIC_ENCRYPTION, false);
        call.minimize = data.getBooleanExtra(EXTRA_MINIMIZE, false);
        call.minimizeUserId = data.getStringExtra(EXTRA_MINIMIZE_USER_ID);
        call.detachedSignature = data.getByteArrayExtra(EXTRA_DETACHED_SIGNATURE);
        call.senderAddress = data.getStringExtra(EXTRA_SENDER_ADDRESS);
        final char[] passphrase = data.getCharArrayExtra(EXTRA_PASSPHRASE);
        if (passphrase != null) {
            final java.nio.ByteBuffer encoded = java.nio.charset.StandardCharsets.UTF_8.encode(
                    java.nio.CharBuffer.wrap(passphrase));
            call.passphrase = new byte[encoded.remaining()];
            encoded.get(call.passphrase);
            if (encoded.hasArray()) Arrays.fill(encoded.array(), (byte) 0);
            // Not wiped here: interaction() copies the request into the intent
            // it hands back, so it is wiped with the call, after the reply.
            call.passphraseChars = passphrase;
        }
        return call;
    }

    private Intent reply(Intent data, OpenPgpApiCall call, Caller caller) {
        switch (call.resultCode) {
            case RESULT_CODE_SUCCESS:
                return success(call);
            case RESULT_CODE_USER_INTERACTION_REQUIRED:
                return interaction(data, call, caller);
            default:
                return error(call.errorId, call.errorMessage);
        }
    }

    private static Intent success(OpenPgpApiCall call) {
        final Intent result = new Intent();
        result.putExtra(RESULT_CODE, RESULT_CODE_SUCCESS);
        if (call.hasResultSignKeyId) {
            result.putExtra(RESULT_SIGN_KEY_ID, call.resultSignKeyId);
            if (call.primaryUserId != null) {
                result.putExtra(RESULT_PRIMARY_USER_ID, call.primaryUserId);
            }
            result.putExtra(RESULT_KEY_CREATION_TIME, call.keyCreationTime);
        }
        if (call.resultKeyIds != null) result.putExtra(RESULT_KEY_IDS, call.resultKeyIds);
        if (call.resultDetachedSignature != null) {
            result.putExtra(RESULT_DETACHED_SIGNATURE, call.resultDetachedSignature);
            result.putExtra(RESULT_SIGNATURE_MICALG, call.micalg);
        }
        if (call.sigResult != -2) {
            result.putExtra(RESULT_SIGNATURE, new OpenPgpSignatureResult(
                    call.sigResult, call.sigPrimaryUserId, call.sigKeyId,
                    call.sigUserIds != null ? Arrays.asList(call.sigUserIds) : null,
                    call.sigConfirmedUserIds != null
                            ? Arrays.asList(call.sigConfirmedUserIds) : null,
                    OpenPgpSignatureResult.SenderStatusResult.values()[Math.max(0, Math.min(
                            call.sigSenderStatus,
                            OpenPgpSignatureResult.SenderStatusResult.values().length - 1))],
                    call.sigTime != 0 ? new Date(call.sigTime) : null));
        }
        if (call.decryption != -2) {
            result.putExtra(RESULT_DECRYPTION, new OpenPgpDecryptionResult(call.decryption));
        }
        if (call.hasMetadata) {
            result.putExtra(RESULT_METADATA, new OpenPgpMetadata(
                    call.metaFilename, call.metaMime, call.metaTime, call.metaSize, null));
        }
        if (call.autocryptStatus >= 0) {
            result.putExtra(RESULT_AUTOCRYPT_STATUS, call.autocryptStatus);
            result.putExtra(RESULT_KEYS_CONFIRMED, call.keysConfirmed);
        }
        return result;
    }

    private static Intent error(int id, String message) {
        final Intent result = new Intent();
        result.putExtra(RESULT_CODE, RESULT_CODE_ERROR);
        result.putExtra(RESULT_ERROR, new OpenPgpError(id, message));
        return result;
    }

    /**
     * The interaction @p call asks for, as a PendingIntent to
     * OpenPgpApiActivity: the caller starts it for a result and then asks
     * again, with the Intent the activity returns.
     */
    private Intent interaction(Intent data, OpenPgpApiCall call, Caller caller) {
        final Intent original = new Intent(data);
        // A binder of the caller's: not kept in an intent of GpgFrontend's.
        original.removeExtra(EXTRA_PROGRESS_MESSENGER);

        final Intent ask = new Intent(this, OpenPgpApiActivity.class);
        ask.putExtra(OpenPgpApiActivity.EXTRA_DATA, original);
        ask.putExtra(OpenPgpApiActivity.EXTRA_MODE, call.interaction);
        ask.putExtra(OpenPgpApiActivity.EXTRA_TEXTS, call.texts);
        ask.putExtra(OpenPgpApiActivity.EXTRA_CHOICE_IDS, call.choiceIds);
        ask.putExtra(OpenPgpApiActivity.EXTRA_CHOICE_LABELS, call.choiceLabels);
        ask.putExtra(OpenPgpApiActivity.EXTRA_CHOICE_CHECKED, call.choiceChecked);
        ask.putExtra(OpenPgpApiActivity.EXTRA_UNLOCK_FPR, call.unlockFpr);
        ask.putExtra(OpenPgpApiActivity.EXTRA_CALLER, caller.pkg);
        ask.putExtra(OpenPgpApiActivity.EXTRA_CALLER_CERT, caller.cert);
        ask.putExtra(OpenPgpApiActivity.EXTRA_CALLER_LABEL, caller.label);

        final PendingIntent pending = PendingIntent.getActivity(
                this, requests.incrementAndGet(), ask,
                PendingIntent.FLAG_ONE_SHOT | PendingIntent.FLAG_CANCEL_CURRENT
                        | PendingIntent.FLAG_IMMUTABLE);
        final Intent result = new Intent();
        result.putExtra(RESULT_CODE, RESULT_CODE_USER_INTERACTION_REQUIRED);
        result.putExtra(RESULT_INTENT, pending);
        return result;
    }

    /** All of @p input; null when it is larger than MAX_INPUT or unreadable. */
    private static byte[] readAll(ParcelFileDescriptor input) {
        // Grown by hand, not in a ByteArrayOutputStream: the input is often a
        // mail's plaintext, and every array left behind is wiped first.
        final long size = input.getStatSize();
        byte[] buffer = new byte[size > 0 && size < MAX_INPUT ? (int) size + 1 : 64 * 1024];
        int length = 0;
        boolean complete = false;
        try (InputStream in = new ParcelFileDescriptor.AutoCloseInputStream(input)) {
            int read;
            while ((read = in.read(buffer, length, buffer.length - length)) > 0) {
                length += read;
                if (length > MAX_INPUT) return null;
                if (length == buffer.length) {
                    final byte[] grown = Arrays.copyOf(buffer,
                            (int) Math.min((long) MAX_INPUT + 1, buffer.length * 2L));
                    Arrays.fill(buffer, (byte) 0);
                    buffer = grown;
                }
            }
            complete = true;
        } catch (IOException e) {
            Log.w(TAG, "OpenPGP API: input not read", e);
            return null;
        } finally {
            if (!complete) Arrays.fill(buffer, (byte) 0);
        }
        final byte[] all = Arrays.copyOf(buffer, length);
        Arrays.fill(buffer, (byte) 0);
        return all;
    }

    private static boolean write(ParcelFileDescriptor output, byte[] bytes) {
        try {
            final OutputStream out = new ParcelFileDescriptor.AutoCloseOutputStream(output);
            out.write(bytes);
            out.close();
            return true;
        } catch (IOException e) {
            Log.w(TAG, "OpenPGP API: output not written", e);
            return false;
        }
    }

    private static void close(ParcelFileDescriptor descriptor) {
        if (descriptor == null) return;
        try {
            descriptor.close();
        } catch (IOException ignored) {
            // closed already
        }
    }
}
