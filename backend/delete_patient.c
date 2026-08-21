/* ============================================================
   delete_patient.c
   Loads data/patients.dat, removes the record with the given
   id, and rewrites the file.

   stdin  : {"id": 1001}
   stdout : {"success": true, "message": "Record deleted."}
            {"success": false, "message": "Patient ID 1001 not found."}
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

    for (int i = index; i < patientCount - 1; i++) {
        patients[i] = patients[i + 1];
    }
    patientCount--;

    if (!savePatients()) {
        return errorOut("Could not save updated file to disk.", 1);
    }

    cJSON *res = cJSON_CreateObject();
    cJSON_AddBoolToObject(res, "success", 1);
    cJSON_AddStringToObject(res, "message", "Record deleted.");
    char *out = cJSON_PrintUnformatted(res);
    printf("%s\n", out);
    free(out);
    cJSON_Delete(res);
    return 0;
}
