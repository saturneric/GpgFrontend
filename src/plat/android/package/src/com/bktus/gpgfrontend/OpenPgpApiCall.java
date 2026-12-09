// SPDX-License-Identifier: GPL-3.0-or-later

package com.bktus.gpgfrontend;

/**
 * One call of the OpenPGP API as OpenPgpApiService hands it to the native side
 * (PlatformOpenPgpApi.h), and the reply the native side writes back into it.
 * Plain fields, read and written over JNI; "absent" is spelled out where the
 * API tells an extra left out from one given.
 */
final class OpenPgpApiCall {
    // What was asked.
    String action;
    String caller;
    String callerLabel;
    String callerCert;
    String[] userIds;
    long[] keyIds;
    long[] keyIdsSelected;  // null: absent
    boolean hasSignKeyId;
    long signKeyId;
    boolean hasPreselectKeyId;
    long preselectKeyId;
    String userId;
    boolean hasKeyId;
    long keyId;
    int armor = -1;  // -1 absent, 0 binary, 1 armored
    String originalFilename;
    boolean opportunistic;
    boolean minimize;
    String minimizeUserId;
    byte[] detachedSignature;
    String senderAddress;
    byte[] passphrase;
    // The request's own copy, as the intent carried it: wiped with the rest,
    // once the reply is made and any intent copying the request is sent.
    char[] passphraseChars;
    byte[] input;  // null: no input stream
    boolean hasOutput;

    // The reply.
    int resultCode;
    int errorId;
    String errorMessage;
    byte[] output;
    int interaction;
    String[] texts;
    long[] choiceIds;
    String[] choiceLabels;
    boolean[] choiceChecked;
    String unlockFpr;
    boolean hasResultSignKeyId;
    long resultSignKeyId;
    String primaryUserId;
    long keyCreationTime;
    long[] resultKeyIds;  // null: absent
    byte[] resultDetachedSignature;
    String micalg;
    int sigResult = -2;  // -2: no signature result
    String sigPrimaryUserId;
    long sigKeyId;
    String[] sigUserIds;
    String[] sigConfirmedUserIds;
    int sigSenderStatus;
    long sigTime;  // 0: none
    int decryption = -2;  // -2: no decryption result
    boolean hasMetadata;
    String metaFilename;
    String metaMime;
    long metaTime;
    long metaSize;
    int autocryptStatus = -1;  // -1: none
    boolean keysConfirmed;
    // An address lookup's rows (OpenPgpApiProvider); null: none.
    String[] rowAddresses;
    String[] rowUserIds;
    long[] rowStatus;

    /** Wipe what the call carried that must not linger in the Java heap. */
    void wipe() {
        if (passphrase != null) java.util.Arrays.fill(passphrase, (byte) 0);
        if (passphraseChars != null) java.util.Arrays.fill(passphraseChars, '\0');
        if (input != null) java.util.Arrays.fill(input, (byte) 0);
        if (output != null) java.util.Arrays.fill(output, (byte) 0);
    }
}
