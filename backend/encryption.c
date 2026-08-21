/* ============================================================
   encryption.c
   Implementation of the XOR + hex cipher declared in
   encryption.h. See that file for the design rationale.
   ============================================================ */

#include <stdio.h>
#include <string.h>
#include "encryption.h"

/* Converts a single 4-bit value (0-15) into its hex character. */
static char nibbleToHex(unsigned char nibble) {
    if (nibble < 10) return (char)('0' + nibble);
    return (char)('a' + (nibble - 10));
}

/* Converts a hex character ('0'-'9', 'a'-'f', 'A'-'F') back into
   its 4-bit value. Returns 0 for invalid input (defensive). */
static unsigned char hexToNibble(char c) {
    if (c >= '0' && c <= '9') return (unsigned char)(c - '0');
    if (c >= 'a' && c <= 'f') return (unsigned char)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (unsigned char)(c - 'A' + 10);
    return 0;
}

void encryptField(const char *plainText, char *outHex, int outHexSize) {
    int keyLen = (int)strlen(ENCRYPTION_KEY);
    int plainLen = (int)strlen(plainText);
    int needed = plainLen * 2 + 1;

    if (keyLen == 0 || outHexSize < needed) {
        /* Not enough room / bad key -> emit empty string safely. */
        if (outHexSize > 0) outHex[0] = '\0';
        return;
    }

    int writePos = 0;
    for (int i = 0; i < plainLen; i++) {
        unsigned char plainByte = (unsigned char)plainText[i];
        unsigned char keyByte   = (unsigned char)ENCRYPTION_KEY[i % keyLen];
        unsigned char cipherByte = plainByte ^ keyByte;

        outHex[writePos++] = nibbleToHex((cipherByte >> 4) & 0x0F);
        outHex[writePos++] = nibbleToHex(cipherByte & 0x0F);
    }
    outHex[writePos] = '\0';
}

void decryptField(const char *hexText, char *outPlain, int outPlainSize) {
    int keyLen = (int)strlen(ENCRYPTION_KEY);
    int hexLen = (int)strlen(hexText);

    /* A valid hex string must have an even length. */
    if (keyLen == 0 || hexLen % 2 != 0) {
        if (outPlainSize > 0) outPlain[0] = '\0';
        return;
    }

    int plainLen = hexLen / 2;
    if (outPlainSize < plainLen + 1) {
        if (outPlainSize > 0) outPlain[0] = '\0';
        return;
    }

    for (int i = 0; i < plainLen; i++) {
        unsigned char highNibble = hexToNibble(hexText[i * 2]);
        unsigned char lowNibble  = hexToNibble(hexText[i * 2 + 1]);
        unsigned char cipherByte = (unsigned char)((highNibble << 4) | lowNibble);
        unsigned char keyByte    = (unsigned char)ENCRYPTION_KEY[i % keyLen];

        outPlain[i] = (char)(cipherByte ^ keyByte);
    }
    outPlain[plainLen] = '\0';
}
