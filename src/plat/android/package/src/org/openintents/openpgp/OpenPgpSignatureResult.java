// SPDX-License-Identifier: GPL-3.0-or-later

package org.openintents.openpgp;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;

/**
 * What a message's signature says, in the OpenPGP API's parcel layout
 * (version 5; see OpenPgpError).
 */
public final class OpenPgpSignatureResult implements Parcelable {
    public static final int PARCELABLE_VERSION = 5;

    public static final int RESULT_NO_SIGNATURE = -1;
    public static final int RESULT_INVALID_SIGNATURE = 0;
    public static final int RESULT_VALID_KEY_CONFIRMED = 1;
    public static final int RESULT_KEY_MISSING = 2;
    public static final int RESULT_VALID_KEY_UNCONFIRMED = 3;
    public static final int RESULT_INVALID_KEY_REVOKED = 4;
    public static final int RESULT_INVALID_KEY_EXPIRED = 5;
    public static final int RESULT_INVALID_KEY_INSECURE = 6;
    public static final int RESULT_INVALID_NOT_INTENDED_RECIPIENT = 7;

    /** Whether the signer's key names the sender's address. */
    public enum SenderStatusResult {
        UNKNOWN, USER_ID_CONFIRMED, USER_ID_UNCONFIRMED, USER_ID_MISSING
    }

    /** Autocrypt's view of the signer; GpgFrontend keeps none, so never set. */
    public enum AutocryptPeerResult { OK, NEW, MISMATCH }

    private int result = RESULT_NO_SIGNATURE;
    private String primaryUserId;
    private long keyId;
    private ArrayList<String> userIds;
    private ArrayList<String> confirmedUserIds;
    private SenderStatusResult senderStatusResult;
    private Date signatureTimestamp;
    private AutocryptPeerResult autocryptPeerResult;

    public OpenPgpSignatureResult(int result, String primaryUserId, long keyId,
                                  List<String> userIds, List<String> confirmedUserIds,
                                  SenderStatusResult senderStatusResult,
                                  Date signatureTimestamp) {
        this.result = result;
        this.primaryUserId = primaryUserId;
        this.keyId = keyId;
        this.userIds = userIds != null ? new ArrayList<>(userIds) : null;
        this.confirmedUserIds =
                confirmedUserIds != null ? new ArrayList<>(confirmedUserIds) : null;
        this.senderStatusResult = senderStatusResult;
        this.signatureTimestamp = signatureTimestamp;
    }

    private OpenPgpSignatureResult() {}

    public int getResult() { return result; }

    public String getPrimaryUserId() { return primaryUserId; }

    public long getKeyId() { return keyId; }

    public List<String> getUserIds() { return userIds; }

    public SenderStatusResult getSenderStatus() { return senderStatusResult; }

    @Override
    public int describeContents() { return 0; }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeInt(PARCELABLE_VERSION);
        final int sizeAt = dest.dataPosition();
        dest.writeInt(0);
        final int start = dest.dataPosition();
        // version 1; the byte is what was once "signature only"
        dest.writeInt(result);
        dest.writeByte((byte) 0);
        dest.writeString(primaryUserId);
        dest.writeLong(keyId);
        // version 2
        dest.writeStringList(userIds);
        // version 3
        ParcelFrame.writeEnum(dest, senderStatusResult);
        dest.writeStringList(confirmedUserIds);
        // version 4
        if (signatureTimestamp != null) {
            dest.writeInt(1);
            dest.writeLong(signatureTimestamp.getTime());
        } else {
            dest.writeInt(0);
        }
        // version 5
        ParcelFrame.writeEnum(dest, autocryptPeerResult);
        ParcelFrame.close(dest, sizeAt, start);
    }

    public static final Creator<OpenPgpSignatureResult> CREATOR =
            new Creator<OpenPgpSignatureResult>() {
        @Override
        public OpenPgpSignatureResult createFromParcel(Parcel source) {
            final int version = source.readInt();
            final int size = source.readInt();
            final int start = source.dataPosition();
            final OpenPgpSignatureResult value = new OpenPgpSignatureResult();
            value.result = source.readInt();
            source.readByte();
            value.primaryUserId = source.readString();
            value.keyId = source.readLong();
            if (version > 1) value.userIds = source.createStringArrayList();
            if (version > 2) {
                value.senderStatusResult = ParcelFrame.readEnum(
                        source, SenderStatusResult.values(), SenderStatusResult.UNKNOWN);
                value.confirmedUserIds = source.createStringArrayList();
            }
            if (version > 3 && source.readInt() > 0) {
                value.signatureTimestamp = new Date(source.readLong());
            }
            if (version > 4) {
                value.autocryptPeerResult =
                        ParcelFrame.readEnum(source, AutocryptPeerResult.values(), null);
            }
            source.setDataPosition(start + size);
            return value;
        }

        @Override
        public OpenPgpSignatureResult[] newArray(int size) {
            return new OpenPgpSignatureResult[size];
        }
    };
}
