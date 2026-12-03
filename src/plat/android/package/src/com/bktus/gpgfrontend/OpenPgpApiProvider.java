// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;

/**
 * The part of OpenKeychain's surface a mail application's recipient field
 * reads: "<package>.provider.exported/autocrypt_status". Thunderbird for
 * Android marks each recipient by it (a key of the person's own, another's,
 * or none) and suggests addresses from it as one types.
 *
 * Asked with addresses, it gives a row for each; asked with one pattern
 * holding '%' (SQL's LIKE), the keyring's addresses whose user ID matches.
 * The native side answers (kOpenPgpApiAddressLookup), and only an
 * application the person allowed: anyone else, or any call while
 * GpgFrontend is not serving, gets no cursor, which callers read as "no
 * key".
 */
public final class OpenPgpApiProvider extends ContentProvider {
    static final String PATH_AUTOCRYPT_STATUS = "autocrypt_status";
    static final String ACTION_ADDRESS_LOOKUP = "com.bktus.gpgfrontend.action.ADDRESS_LOOKUP";

    static final String COLUMN_ADDRESS = "address";
    static final String COLUMN_UID_ADDRESS = "uid_address";
    static final String COLUMN_UID_KEY_STATUS = "uid_key_status";
    static final String COLUMN_UID_CANDIDATES = "uid_candidates";
    static final String COLUMN_AUTOCRYPT_KEY_STATUS = "autocrypt_key_status";

    private static final String[] DEFAULT_COLUMNS = {
        COLUMN_ADDRESS, COLUMN_UID_ADDRESS, COLUMN_UID_KEY_STATUS,
        COLUMN_UID_CANDIDATES, COLUMN_AUTOCRYPT_KEY_STATUS,
    };

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public Cursor query(Uri uri, String[] projection, String selection,
                        String[] selectionArgs, String sortOrder) {
        if (!PATH_AUTOCRYPT_STATUS.equals(uri.getLastPathSegment())
                || uri.getPathSegments().size() != 1) {
            return null;
        }
        if (selectionArgs == null || selectionArgs.length == 0
                || !OpenPgpApiService.isServing()) {
            return null;
        }
        final OpenPgpApiService.Caller caller =
                OpenPgpApiService.identifyCaller(getContext().getPackageManager());
        if (caller == null) return null;

        final OpenPgpApiCall call = new OpenPgpApiCall();
        call.action = ACTION_ADDRESS_LOOKUP;
        call.caller = caller.pkg;
        call.callerLabel = caller.label;
        call.callerCert = caller.cert;
        call.userIds = selectionArgs;
        OpenPgpApiService.nativeExecute(call);
        if (call.resultCode != OpenPgpApiService.RESULT_CODE_SUCCESS) return null;

        final String[] columns = projection != null ? projection : DEFAULT_COLUMNS;
        final MatrixCursor cursor = new MatrixCursor(columns);
        final int rows = call.rowAddresses != null ? call.rowAddresses.length : 0;
        for (int i = 0; i < rows; ++i) {
            final Object[] values = new Object[columns.length];
            for (int c = 0; c < columns.length; ++c) {
                values[c] = column(columns[c], call, i);
            }
            cursor.addRow(values);
        }
        return cursor;
    }

    private static Object column(String name, OpenPgpApiCall call, int row) {
        final String userId = call.rowUserIds[row];
        switch (name) {
            case COLUMN_ADDRESS:
                return call.rowAddresses[row];
            case COLUMN_UID_ADDRESS:
                return userId != null && !userId.isEmpty() ? userId : null;
            case COLUMN_UID_KEY_STATUS:
                return (int) call.rowStatus[row];
            case COLUMN_UID_CANDIDATES:
                return call.rowStatus[row] > 0 ? 1 : 0;
            case COLUMN_AUTOCRYPT_KEY_STATUS:
                // No Autocrypt peer state is kept (UPDATE_AUTOCRYPT_PEER).
                return 0;
            default:
                return null;
        }
    }

    @Override
    public String getType(Uri uri) {
        return null;
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        throw new UnsupportedOperationException();
    }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) {
        throw new UnsupportedOperationException();
    }

    @Override
    public int update(Uri uri, ContentValues values, String selection,
                      String[] selectionArgs) {
        throw new UnsupportedOperationException();
    }
}
