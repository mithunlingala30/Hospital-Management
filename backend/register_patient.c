/* ============================================================
   register_patient.c
   Module 1: Patient Registration.
   Loads data/patients.dat, assigns the next patient ID, appends
   the new (encrypted) record, and rewrites the file.

   stdin  : {"name": "Asha Rao", "age": 34, "gender": "Female",
             "contact": "9876543210", "address": "12 MG Road, Chennai",
             "medicalHistory": "Penicillin allergy"}
   stdout : {"success": true, "patientID": 1001, "message": "Patient registered."}
   ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "patient.h"
#include "common.h"

int main(void) {
    char *input = readStdinAll();
    if (input == NULL) return errorOut("No input received.", 1);

    cJSON *req = cJSON_Parse(input);
    free(input);
    if (req == NULL) return errorOut("Invalid JSON input.", 1);

    cJSON *jName = cJSON_GetObjectItem(req, "name");
    cJSON *jAge = cJSON_GetObjectItem(req, "age");
    cJSON *jGender = cJSON_GetObjectItem(req, "gender");
    cJSON *jContact = cJSON_GetObjectItem(req, "contact");
    cJSON *jAddress = cJSON_GetObjectItem(req, "address");
    cJSON *jHistory = cJSON_GetObjectItem(req, "medicalHistory");

    if (!cJSON_IsString(jName) || strlen(jName->valuestring) == 0 ||
        !cJSON_IsNumber(jAge) || !cJSON_IsString(jGender)) {
        cJSON_Delete(req);
        return errorOut("name, age and gender are required.", 1);
    }

    loadPatients();

    if (patientCount >= MAX_PATIENTS) {
        cJSON_Delete(req);
        return errorOut("Patient list is full.", 1);
    }

    Patient *p = &patients[patientCount];
    memset(p, 0, sizeof(Patient));

    p->patientID = nextPatientId();
    strncpy(p->name, jName->valuestring, sizeof(p->name) - 1);
    p->age = (int)jAge->valuedouble;
    strncpy(p->gender, cJSON_IsString(jGender) ? jGender->valuestring : "", sizeof(p->gender) - 1);
    strncpy(p->contact, cJSON_IsString(jContact) ? jContact->valuestring : "", sizeof(p->contact) - 1);
    strncpy(p->address, cJSON_IsString(jAddress) ? jAddress->valuestring : "", sizeof(p->address) - 1);
    strncpy(p->medicalHistory, cJSON_IsString(jHistory) ? jHistory->valuestring : "", sizeof(p->medicalHistory) - 1);

    sanitizePipes(p->name);
    sanitizePipes(p->gender);

    p->status = STATUS_ACTIVE;
    p->currentDiagnosis[0] = '\0';
    p->prescription[0] = '\0';

    patientCount++;
    cJSON_Delete(req);

    if (!savePatients()) {
        return errorOut("Could not save patient record to disk.", 1);
    }

    cJSON *res = cJSON_CreateObject();
    cJSON_AddBoolToObject(res, "success", 1);
    cJSON_AddNumberToObject(res, "patientID", p->patientID);
    cJSON_AddStringToObject(res, "message", "Patient registered.");
    char *out = cJSON_PrintUnformatted(res);
    printf("%s\n", out);
    free(out);
    cJSON_Delete(res);
    return 0;
}
