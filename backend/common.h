/* ============================================================
   common.h
   ------------------------------------------------------------
   Shared config + the local encrypted flat-file storage layer
   used by every backend program (register_patient, search_patient,
   list_patients, update_patient, delete_patient, flag_critical,
   discharge_patient).

   ARCHITECTURE
   Each backend program is a small standalone command-line tool:
     1. it reads ONE JSON request object from stdin,
     2. it calls loadPatients() to read data/patients.dat into
        memory (decrypting sensitive fields as it goes),
     3. it does its specific job (add/find/update/delete/etc.),
     4. if it changed anything, it calls savePatients() to
        rewrite data/patients.dat from scratch (re-encrypting
        sensitive fields),
     5. it prints ONE JSON response object to stdout.

   dev-server/app.py (FastAPI) runs these as subprocesses, so the
   web app is really just a thin HTTP layer in front of this
   file-handling C code - all storage and business logic stays
   in C, matching the original console program's design.
   ============================================================ */

#ifndef COMMON_H
#define COMMON_H

#include "patient.h"

/* Every backend binary is built to run with its working
   directory set to HospitalSystem/backend/, so "../data/..."
   reaches the data folder. */
#define LOCAL_DATA_FILE "../data/patients.dat"
#define MAX_PATIENTS 500

#define MAX_LINE  4096
#define MAX_FIELD 1024

/* ---- flat-file storage (see file_storage.c) ---- */

/* Loads every patient from LOCAL_DATA_FILE into the global
   `patients[]` array, decrypting sensitive fields as it reads.
   Sets `patientCount`. Returns the number of records loaded (0
   if the file does not exist yet - that's fine on first run). */
int loadPatients(void);

/* Rewrites LOCAL_DATA_FILE from scratch using the current
   in-memory `patients[]` array, encrypting sensitive fields as
   it writes. Returns 1 on success, 0 on failure. */
int savePatients(void);

/* ---- small helpers shared by every program ---- */

void trimNewline(char *s);
void sanitizePipes(char *s);
char *readStdinAll(void);

/* Next unused patient ID (max existing ID + 1, starting at 1001). */
int nextPatientId(void);

/* Returns the index in patients[] for this id, or -1. */
int findPatientIndexById(int id);

/* Returns the index of the first (case-insensitive, partial)
   name match in patients[], or -1. */
int findPatientIndexByName(const char *nameQuery);

/* Prints {"success": false, "message": "<msg>"} to stdout and
   returns exitCode, for a clean `return errorOut(...)` in main(). */
int errorOut(const char *msg, int exitCode);

#endif /* COMMON_H */
