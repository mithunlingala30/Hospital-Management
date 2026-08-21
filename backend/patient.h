/* ============================================================
   patient.h
   Defines the core Patient record used across the whole system.

   Fields marked "(encrypted)" are stored ON DISK and IN FIREBASE
   as hex-encoded ciphertext (see encryption.h). They are only
   ever decrypted in memory, right before being shown to a user.
   ============================================================ */

#ifndef PATIENT_H
#define PATIENT_H

typedef enum {
    STATUS_ACTIVE = 0,
    STATUS_CRITICAL = 1,
    STATUS_DISCHARGED = 2
} PatientStatus;

typedef struct {
    int  patientID;                  /* plain  - used as the record key   */
    char name[60];                   /* plain  - needed for name search   */
    int  age;                        /* plain                              */
    char gender[12];                 /* plain                              */

    char contact[128];               /* encrypted */
    char address[256];               /* encrypted */
    char medicalHistory[512];        /* encrypted */
    char currentDiagnosis[256];      /* encrypted */
    char prescription[256];          /* encrypted */

    PatientStatus status;            /* plain  - Active/Critical/Discharged */
} Patient;

/* In-memory table of all loaded patients. Kept simple (a fixed
   array) to match a typical C-programming capstone scope. */
extern Patient patients[];
extern int patientCount;

#endif /* PATIENT_H */
