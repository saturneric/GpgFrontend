// SPDX-License-Identifier: GPL-3.0-or-later

package org.openintents.openpgp;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.Date;

/**
 * A key a mail application found in an Autocrypt header, in the OpenPGP
 * API's parcel layout (version 1; see OpenPgpError). GpgFrontend only reads
 * it: a request whose extras hold one must still unmarshal, and reading any
 * extra unmarshals them all. The key itself is never imported.
 */
public final class AutocryptPeerUpdate implements Parcelable {
    public static final int PARCELABLE_VERSION = 1;

    public enum PreferEncrypt { NOPREFERENCE, MUTUAL }

    private byte[] keyData;
    private Date effectiveDate;
    private PreferEncrypt preferEncrypt;

    private AutocryptPeerUpdate() {}

    @Override
    public int describeContents() { return 0; }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeInt(PARCELABLE_VERSION);
        final int sizeAt = dest.dataPosition();
        dest.writeInt(0);
        final int start = dest.dataPosition();
        dest.writeByteArray(keyData);
        if (effectiveDate != null) {
            dest.writeInt(1);
            dest.writeLong(effectiveDate.getTime());
        } else {
            dest.writeInt(0);
        }
        dest.writeInt(preferEncrypt == null ? 0 : preferEncrypt.ordinal());
        ParcelFrame.close(dest, sizeAt, start);
    }

    public static final Creator<AutocryptPeerUpdate> CREATOR =
            new Creator<AutocryptPeerUpdate>() {
        @Override
        public AutocryptPeerUpdate createFromParcel(Parcel source) {
            source.readInt();  // version
            final int size = source.readInt();
            final int start = source.dataPosition();
            final AutocryptPeerUpdate value = new AutocryptPeerUpdate();
            value.keyData = source.createByteArray();
            if (source.readInt() != 0) value.effectiveDate = new Date(source.readLong());
            final int prefer = source.readInt();
            final PreferEncrypt[] values = PreferEncrypt.values();
            value.preferEncrypt = prefer >= 0 && prefer < values.length
                    ? values[prefer] : PreferEncrypt.NOPREFERENCE;
            source.setDataPosition(start + size);
            return value;
        }

        @Override
        public AutocryptPeerUpdate[] newArray(int size) { return new AutocryptPeerUpdate[size]; }
    };
}
