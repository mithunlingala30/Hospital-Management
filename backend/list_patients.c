/* ============================================================
   list_patients.c
   Loads data/patients.dat and returns every patient as JSON.
   Used for the admin dashboard's "View all patients" table.

   stdin  : {} (no input needed, but reads/ignores stdin safely)
   stdout : {"success": true, "patients": [ {...}, {...} ]}
   ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "patient.h"
#include "common.h"

static const char *statusToString(PatientStatus s) {
    switch (s) {
        case STATUS_ACTIVE:     return "Active";
        case STATUS_CRITICAL:   return "Critical";
        case STATUS_DISCHARGED: return "Discharged";
        default:                return "Unknown";
    }
}

int main(void) {
    char *input = readStdinAll();
    if (input) free(input); /* not needed, just drain stdin cleanly */

    loadPatients();

    cJSON *list = cJSON_CreateArray();
    for (int i = 0; i < patientCount; i++) {
        Patient *p = &patients[i];
        cJSON *item = cJSON_CreateObject();
        cJSON_AddNumberToObject(item, "patientID", p->patientID);
        cJSON_AddStringToObject(item, "name", p->name);
        cJSON_AddNumberToObject(item, "age", p->age);
        cJSON_AddStringToObject(item, "gender", p->gender);
        cJSON_AddStringToObject(item, "status", statusToString(p->status));
        cJSON_AddStringToObject(item, "currentDiagnosis", p->currentDiagnosis);
        cJSON_AddItemToArray(list, item);
    }

    cJSON *res = cJSON_CreateObject();
    cJSON_AddBoolToObject(res, "success", 1);
    cJSON_AddItemToObject(res, "patients", list);
    char *out = cJSON_PrintUnformatted(res);
    printf("%s\n", out);
    free(out);
    cJSON_Delete(res);
    return 0;
}
