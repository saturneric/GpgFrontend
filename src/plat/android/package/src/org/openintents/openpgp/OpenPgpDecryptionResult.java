// SPDX-License-Identifier: GPL-3.0-or-later

package org.openintents.openpgp;

import android.os.Parcel;
import android.os.Parcelable;

/**
 * Whether a message was encrypted, in the OpenPGP API's parcel layout
 * (version 2; see OpenPgpError). GpgFrontend never hands out session keys.
 */
public final class OpenPgpDecryptionResult implements Parcelable {
    public static final int PARCELABLE_VERSION = 2;

    public static final int RESULT_NOT_ENCRYPTED = -1;
    public static final int RESULT_INSECURE = 0;
    public static final int RESULT_ENCRYPTED = 1;

    private int result;
    private byte[] sessionKey;
    private byte[] decryptedSessionKey;

    public OpenPgpDecryptionResult(int result) {
        this.result = result;
    }

    public int getResult() { return result; }

    @Override
    public int describeContents() { return 0; }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeInt(PARCELABLE_VERSION);
        final int sizeAt = dest.dataPosition();
        dest.writeInt(0);
        final int start = dest.dataPosition();
        // version 1
        dest.writeInt(result);
        // version 2
        dest.writeByteArray(sessionKey);
        dest.writeByteArray(decryptedSessionKey);
        ParcelFrame.close(dest, sizeAt, start);
    }

    public static final Creator<OpenPgpDecryptionResult> CREATOR =
            new Creator<OpenPgpDecryptionResult>() {
        @Override
        public OpenPgpDecryptionResult createFromParcel(Parcel source) {
            final int version = source.readInt();
            final int size = source.readInt();
            final int start = source.dataPosition();
            final OpenPgpDecryptionResult value = new OpenPgpDecryptionResult(source.readInt());
            if (version > 1) {
                value.sessionKey = source.createByteArray();
                value.decryptedSessionKey = source.createByteArray();
            }
            source.setDataPosition(start + size);
            return value;
        }

        @Override
        public OpenPgpDecryptionResult[] newArray(int size) {
            return new OpenPgpDecryptionResult[size];
        }
    };
}
