/* ============================================================
   update_patient.c
   Module 2: Appointments & Medical Records.
   Loads data/patients.dat, updates the diagnosis and/or
   prescription for one patient, and rewrites the file.

   stdin  : {"id": 1001, "currentDiagnosis": "Viral fever",
             "prescription": "Paracetamol 500mg twice daily"}
             (either field may be omitted to leave it unchanged)
   stdout : {"success": true, "message": "Record updated."}
            {"success": false, "message": "Patient ID 1001 not found."}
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

    cJSON *jId = cJSON_GetObjectItem(req, "id");
    if (!cJSON_IsNumber(jId)) {
        cJSON_Delete(req);
        return errorOut("id is required.", 1);
    }
    int id = (int)jId->valuedouble;

    loadPatients();
    int index = findPatientIndexById(id);
    if (index == -1) {
        cJSON_Delete(req);
        char msg[64];
        snprintf(msg, sizeof(msg), "Patient ID %d not found.", id);
        return errorOut(msg, 0);
    }

    Patient *p = &patients[index];

    cJSON *jDiag = cJSON_GetObjectItem(req, "currentDiagnosis");
    cJSON *jPresc = cJSON_GetObjectItem(req, "prescription");
    if (cJSON_IsString(jDiag) && strlen(jDiag->valuestring) > 0) {
        strncpy(p->currentDiagnosis, jDiag->valuestring, sizeof(p->currentDiagnosis) - 1);
        p->currentDiagnosis[sizeof(p->currentDiagnosis) - 1] = '\0';
    }
    if (cJSON_IsString(jPresc) && strlen(jPresc->valuestring) > 0) {
        strncpy(p->prescription, jPresc->valuestring, sizeof(p->prescription) - 1);
        p->prescription[sizeof(p->prescription) - 1] = '\0';
    }
    cJSON_Delete(req);

    if (!savePatients()) {
        return errorOut("Could not save updated record to disk.", 1);
    }

    cJSON *res = cJSON_CreateObject();
    cJSON_AddBoolToObject(res, "success", 1);
    cJSON_AddStringToObject(res, "message", "Record updated.");
    char *out = cJSON_PrintUnformatted(res);
    printf("%s\n", out);
    free(out);
    cJSON_Delete(res);
    return 0;
}
