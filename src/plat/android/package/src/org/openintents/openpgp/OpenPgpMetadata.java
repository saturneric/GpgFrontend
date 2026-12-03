// SPDX-License-Identifier: GPL-3.0-or-later

package org.openintents.openpgp;

import android.os.Parcel;
import android.os.Parcelable;

/**
 * What a message's literal data says of itself, in the OpenPGP API's parcel
 * layout (version 2; see OpenPgpError).
 */
public final class OpenPgpMetadata implements Parcelable {
    public static final int PARCELABLE_VERSION = 2;

    private String filename;
    private String mimeType;
    private long modificationTime;
    private long originalSize;
    private String charset;

    public OpenPgpMetadata(String filename, String mimeType, long modificationTime,
                           long originalSize, String charset) {
        this.filename = filename;
        this.mimeType = mimeType;
        this.modificationTime = modificationTime;
        this.originalSize = originalSize;
        this.charset = charset;
    }

    public String getFilename() { return filename; }

    public String getMimeType() { return mimeType; }

    public long getModificationTime() { return modificationTime; }

    public long getOriginalSize() { return originalSize; }

    public String getCharset() { return charset; }

    @Override
    public int describeContents() { return 0; }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeInt(PARCELABLE_VERSION);
        final int sizeAt = dest.dataPosition();
        dest.writeInt(0);
        final int start = dest.dataPosition();
        // version 1
        dest.writeString(filename);
        dest.writeString(mimeType);
        dest.writeLong(modificationTime);
        dest.writeLong(originalSize);
        // version 2
        dest.writeString(charset);
        ParcelFrame.close(dest, sizeAt, start);
    }

    public static final Creator<OpenPgpMetadata> CREATOR = new Creator<OpenPgpMetadata>() {
        @Override
        public OpenPgpMetadata createFromParcel(Parcel source) {
            final int version = source.readInt();
            final int size = source.readInt();
            final int start = source.dataPosition();
            final String filename = source.readString();
            final String mimeType = source.readString();
            final long modificationTime = source.readLong();
            final long originalSize = source.readLong();
            final String charset = version > 1 ? source.readString() : null;
            source.setDataPosition(start + size);
            return new OpenPgpMetadata(filename, mimeType, modificationTime, originalSize,
                                       charset);
        }

        @Override
        public OpenPgpMetadata[] newArray(int size) { return new OpenPgpMetadata[size]; }
    };
}
