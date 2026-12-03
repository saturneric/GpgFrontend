// SPDX-License-Identifier: GPL-3.0-or-later

package org.openintents.openpgp;

import android.os.Parcel;
import android.os.Parcelable;

/**
 * An error of the OpenPGP API, as mail applications read it: written to the
 * same parcel layout as the API's own class of this name (version 1), which
 * is what clients unmarshal it with. Every parcelable of the API starts with
 * its version and the size of what follows, so a reader skips fields of a
 * later version it does not know.
 */
public final class OpenPgpError implements Parcelable {
    public static final int PARCELABLE_VERSION = 1;

    public static final int CLIENT_SIDE_ERROR = -1;
    public static final int GENERIC_ERROR = 0;
    public static final int INCOMPATIBLE_API_VERSIONS = 1;
    public static final int NO_OR_WRONG_PASSPHRASE = 2;
    public static final int NO_USER_IDS = 3;
    public static final int OPPORTUNISTIC_MISSING_KEYS = 4;

    private int errorId;
    private String message;

    public OpenPgpError() {}

    public OpenPgpError(int errorId, String message) {
        this.errorId = errorId;
        this.message = message;
    }

    public int getErrorId() { return errorId; }

    public String getMessage() { return message; }

    @Override
    public int describeContents() { return 0; }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeInt(PARCELABLE_VERSION);
        final int sizeAt = dest.dataPosition();
        dest.writeInt(0);
        final int start = dest.dataPosition();
        dest.writeInt(errorId);
        dest.writeString(message);
        ParcelFrame.close(dest, sizeAt, start);
    }

    public static final Creator<OpenPgpError> CREATOR = new Creator<OpenPgpError>() {
        @Override
        public OpenPgpError createFromParcel(Parcel source) {
            source.readInt();  // version: every one has these two fields
            final int size = source.readInt();
            final int start = source.dataPosition();
            final OpenPgpError error = new OpenPgpError();
            error.errorId = source.readInt();
            error.message = source.readString();
            source.setDataPosition(start + size);
            return error;
        }

        @Override
        public OpenPgpError[] newArray(int size) { return new OpenPgpError[size]; }
    };
}
