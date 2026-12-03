// SPDX-License-Identifier: GPL-3.0-or-later

package org.openintents.openpgp;

import android.os.Parcel;

/** The OpenPGP API's parcel frame: a version, then the size of the body. */
final class ParcelFrame {
    private ParcelFrame() {}

    /** Write the size of the body begun at @p start into the slot at @p sizeAt. */
    static void close(Parcel dest, int sizeAt, int start) {
        final int end = dest.dataPosition();
        dest.setDataPosition(sizeAt);
        dest.writeInt(end - start);
        dest.setDataPosition(end);
    }

    /** An enum's ordinal, -1 for none. */
    static void writeEnum(Parcel dest, Enum<?> value) {
        dest.writeInt(value == null ? -1 : value.ordinal());
    }

    /** The value of @p ordinal in @p values; @p fallback when out of range. */
    static <T extends Enum<T>> T readEnum(Parcel source, T[] values, T fallback) {
        final int ordinal = source.readInt();
        if (ordinal < 0) return null;
        return ordinal < values.length ? values[ordinal] : fallback;
    }
}
