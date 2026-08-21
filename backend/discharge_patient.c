/* ============================================================
   discharge_patient.c
   Module 3: Emergency & Discharge.
   Loads data/patients.dat, marks a patient STATUS_DISCHARGED,
   rewrites the file, and returns a discharge summary.

   stdin  : {"id": 1001}
   stdout : {"success": true, "message": "Patient discharged.",
             "summary": {"patientID":1001,"name":"...",
                         "currentDiagnosis":"...","prescription":"..."}}
   ============================================================ */

#include <stdio.h>
#include <stdlib.h>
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
    cJSON_Delete(req);

    loadPatients();
    int index = findPatientIndexById(id);
    if (index == -1) {
        char msg[64];
        snprintf(msg, sizeof(msg), "Patient ID %d not found.", id);
        return errorOut(msg, 0);
    }

    Patient *p = &patients[index];
    p->status = STATUS_DISCHARGED;

    if (!savePatients()) {
        return errorOut("Could not save updated record to disk.", 1);
    }

    cJSON *summary = cJSON_CreateObject();
    cJSON_AddNumberToObject(summary, "patientID", p->patientID);
    cJSON_AddStringToObject(summary, "name", p->name);
    cJSON_AddStringToObject(summary, "currentDiagnosis", p->currentDiagnosis);
    cJSON_AddStringToObject(summary, "prescription", p->prescription);

    cJSON *res = cJSON_CreateObject();
    cJSON_AddBoolToObject(res, "success", 1);
    cJSON_AddStringToObject(res, "message", "Patient discharged.");
    cJSON_AddItemToObject(res, "summary", summary);
    char *out = cJSON_PrintUnformatted(res);
    printf("%s\n", out);
    free(out);
    cJSON_Delete(res);
    return 0;
}
