/* ============================================================
   encryption.h
   ------------------------------------------------------------
   Simple, reversible XOR + hex-encoding cipher used to protect
   sensitive patient fields (contact, address, medical history,
   diagnosis, prescription) before they are written to the local
   file or pushed to Firebase.

   Why XOR + hex?
   - XOR with a repeating key is a classic, easy-to-explain
     symmetric cipher (good for a C-programming capstone).
   - Raw XOR output can contain unprintable / invalid JSON bytes,
     so we hex-encode the result -> a safe ASCII string that can
     be stored in a text file or a Firebase JSON field.
   - The exact same algorithm is re-implemented in JavaScript
     (frontend/js/encryption.js) so the website can decrypt data
     that the C backend encrypted, and vice-versa.

   IMPORTANT: This is an educational cipher for a college project.
   It is NOT meant for real-world medical data protection.
   ============================================================ */

#ifndef ENCRYPTION_H
#define ENCRYPTION_H

/* The shared secret key. Change this to something private before
   you deploy the project. It MUST match ENCRYPTION_KEY in
   frontend/js/encryption.js or the website won't be able to
   decrypt what the C program encrypted. */
#define ENCRYPTION_KEY "SIMATS-HPRS-2026"

/* Encrypts `plainText` and writes the result as a hex string into
   `outHex`. `outHexSize` is the size of the outHex buffer, which
   must be at least (2 * strlen(plainText) + 1) bytes. */
void encryptField(const char *plainText, char *outHex, int outHexSize);

/* Decrypts a hex string produced by encryptField() back into
   plain text, written into `outPlain`. `outPlainSize` is the size
   of the outPlain buffer. */
void decryptField(const char *hexText, char *outPlain, int outPlainSize);

#endif /* ENCRYPTION_H */
