/* ============================================================
   common.c
   Implementation of common.h - see that header for details.

   File format of data/patients.dat (one line per patient,
   fields separated by '|'), unchanged from the original design:

   id|name|age|gender|contactHex|addressHex|historyHex|diagnosisHex|prescriptionHex|status
   ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "patient.h"
#include "encryption.h"
#include "common.h"

/* Definitions of the globals declared `extern` in patient.h */
Patient patients[MAX_PATIENTS];
int patientCount = 0;

char *readStdinAll(void) {
    size_t capacity = 4096;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (buffer == NULL) return NULL;

    int c;
    while ((c = fgetc(stdin)) != EOF) {
        if (length + 1 >= capacity) {
            capacity *= 2;
            char *grown = (char *)realloc(buffer, capacity);
            if (grown == NULL) { free(buffer); return NULL; }
            buffer = grown;
        }
        buffer[length++] = (char)c;
    }
    buffer[length] = '\0';

    if (length == 0) { free(buffer); return NULL; }
    return buffer;
}

void trimNewline(char *s) {
    if (s == NULL) return;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

void sanitizePipes(char *s) {
    if (s == NULL) return;
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] == '|') s[i] = ' ';
    }
}

/* sscanf's "%[^|]" conversion cannot match a zero-length field
   (e.g. a freshly-registered patient with no diagnosis yet), so
   an empty encrypted field is written as a single '-' placeholder
   instead of nothing. These two helpers translate to/from that
   placeholder around encryptField()/decryptField(). */
static void encryptFieldOrDash(const char *plainText, char *outHex, int outHexSize) {
    if (plainText == NULL || plainText[0] == '\0') {
        snprintf(outHex, (size_t)outHexSize, "-");
        return;
    }
    encryptField(plainText, outHex, outHexSize);
}

static void decryptFieldOrDash(const char *hexText, char *outPlain, int outPlainSize) {
    if (hexText == NULL || strcmp(hexText, "-") == 0) {
        if (outPlainSize > 0) outPlain[0] = '\0';
        return;
    }
    decryptField(hexText, outPlain, outPlainSize);
}

int loadPatients(void) {
    FILE *fp = fopen(LOCAL_DATA_FILE, "r");
    if (fp == NULL) {
        patientCount = 0;
        return 0; /* no file yet -> fine on first run */
    }

    char line[2048];
    patientCount = 0;

    while (fgets(line, sizeof(line), fp) != NULL && patientCount < MAX_PATIENTS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char contactHex[300] = "", addressHex[600] = "", historyHex[1200] = "";
        char diagnosisHex[600] = "", prescriptionHex[600] = "";
        int statusInt = 0;

        Patient *p = &patients[patientCount];

        int fields = sscanf(line, "%d|%59[^|]|%d|%11[^|]|%299[^|]|%599[^|]|%1199[^|]|%599[^|]|%599[^|]|%d",
                             &p->patientID, p->name, &p->age, p->gender,
                             contactHex, addressHex, historyHex,
                             diagnosisHex, prescriptionHex, &statusInt);

        if (fields != 10) continue; /* skip malformed lines */

        p->status = (PatientStatus)statusInt;

        decryptFieldOrDash(contactHex, p->contact, sizeof(p->contact));
        decryptFieldOrDash(addressHex, p->address, sizeof(p->address));
        decryptFieldOrDash(historyHex, p->medicalHistory, sizeof(p->medicalHistory));
        decryptFieldOrDash(diagnosisHex, p->currentDiagnosis, sizeof(p->currentDiagnosis));
        decryptFieldOrDash(prescriptionHex, p->prescription, sizeof(p->prescription));

        patientCount++;
    }

    fclose(fp);
    return patientCount;
}

int savePatients(void) {
    FILE *fp = fopen(LOCAL_DATA_FILE, "w");
    if (fp == NULL) return 0;

    char contactHex[300], addressHex[600], historyHex[1200];
    char diagnosisHex[600], prescriptionHex[600];

    for (int i = 0; i < patientCount; i++) {
        Patient *p = &patients[i];

        encryptFieldOrDash(p->contact, contactHex, sizeof(contactHex));
        encryptFieldOrDash(p->address, addressHex, sizeof(addressHex));
        encryptFieldOrDash(p->medicalHistory, historyHex, sizeof(historyHex));
        encryptFieldOrDash(p->currentDiagnosis, diagnosisHex, sizeof(diagnosisHex));
        encryptFieldOrDash(p->prescription, prescriptionHex, sizeof(prescriptionHex));

        fprintf(fp, "%d|%s|%d|%s|%s|%s|%s|%s|%s|%d\n",
                p->patientID, p->name, p->age, p->gender,
                contactHex, addressHex, historyHex,
                diagnosisHex, prescriptionHex, (int)p->status);
    }

    fclose(fp);
    return 1;
}

int nextPatientId(void) {
    int maxID = 1000;
    for (int i = 0; i < patientCount; i++) {
        if (patients[i].patientID > maxID) maxID = patients[i].patientID;
    }
    return maxID + 1;
}

int findPatientIndexById(int id) {
    for (int i = 0; i < patientCount; i++) {
        if (patients[i].patientID == id) return i;
    }
    return -1;
}

static int containsCaseInsensitive(const char *haystack, const char *needle) {
    if (strlen(needle) == 0) return 0;
    char h[256], n[256];
    int i;
    for (i = 0; haystack[i] && i < 255; i++) h[i] = (char)tolower((unsigned char)haystack[i]);
    h[i] = '\0';
    for (i = 0; needle[i] && i < 255; i++) n[i] = (char)tolower((unsigned char)needle[i]);
    n[i] = '\0';
    return strstr(h, n) != NULL;
}

int findPatientIndexByName(const char *nameQuery) {
    for (int i = 0; i < patientCount; i++) {
        if (containsCaseInsensitive(patients[i].name, nameQuery)) return i;
    }
    return -1;
}

int errorOut(const char *msg, int exitCode) {
    /* Minimal hand-rolled JSON (no cJSON dependency here) so this
       helper works even before cJSON is included by main files
       that need it - callers that already use cJSON can also just
       call this directly since the output is plain stdout text. */
    printf("{\"success\": false, \"message\": \"%s\"}\n", msg);
    return exitCode;
}
