/* ============================================================
   search_patient.c
   Loads data/patients.dat and looks up one patient by ID or by
   (partial, case-insensitive) name.

   stdin  : {"id": 1001}
            {"name": "asha"}
   stdout : {"success": true, "patient": {...full decrypted record...}}
            {"success": false, "message": "No matching patient found."}
   ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    if (input == NULL) return errorOut("No input received.", 1);

    cJSON *req = cJSON_Parse(input);
    free(input);
    if (req == NULL) return errorOut("Invalid JSON input.", 1);

    loadPatients();

    int index = -1;
    cJSON *jId = cJSON_GetObjectItem(req, "id");
    cJSON *jName = cJSON_GetObjectItem(req, "name");

    if (cJSON_IsNumber(jId)) {
        index = findPatientIndexById((int)jId->valuedouble);
    } else if (cJSON_IsString(jName)) {
        index = findPatientIndexByName(jName->valuestring);
    } else {
        cJSON_Delete(req);
        return errorOut("Provide either 'id' or 'name' to search.", 1);
    }
    cJSON_Delete(req);

    if (index == -1) {
        return errorOut("No matching patient found.", 0);
    }

    Patient *p = &patients[index];
    cJSON *patient = cJSON_CreateObject();
    cJSON_AddNumberToObject(patient, "patientID", p->patientID);
    cJSON_AddStringToObject(patient, "name", p->name);
    cJSON_AddNumberToObject(patient, "age", p->age);
    cJSON_AddStringToObject(patient, "gender", p->gender);
    cJSON_AddStringToObject(patient, "contact", p->contact);
    cJSON_AddStringToObject(patient, "address", p->address);
    cJSON_AddStringToObject(patient, "medicalHistory", p->medicalHistory);
    cJSON_AddStringToObject(patient, "currentDiagnosis", p->currentDiagnosis);
    cJSON_AddStringToObject(patient, "prescription", p->prescription);
    cJSON_AddStringToObject(patient, "status", statusToString(p->status));

    cJSON *res = cJSON_CreateObject();
    cJSON_AddBoolToObject(res, "success", 1);
    cJSON_AddItemToObject(res, "patient", patient);
    char *out = cJSON_PrintUnformatted(res);
    printf("%s\n", out);
    free(out);
    cJSON_Delete(res);
    return 0;
}
