#include "parser.h"

#include <cjson/cJSON.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

bool parse_telemetry(const char *payload, size_t payload_len, TelemetryData *out) {
    if (payload == NULL || payload_len == 0 || out == NULL) {
        fprintf(stderr, "Empty payload\n");
        return false;
    }

    cJSON *root = cJSON_ParseWithLength(payload, payload_len);
    if (root == NULL) {
        fprintf(stderr, "Broken JSON received\n");
        return false;
    }

    if (!cJSON_IsObject(root)) {
        fprintf(stderr, "JSON is not an object\n");
        cJSON_Delete(root);
        return false;
    }

    const cJSON *device_id = cJSON_GetObjectItemCaseSensitive(root, "device_id");
    const cJSON *temperature = cJSON_GetObjectItemCaseSensitive(root, "temperature");
    const cJSON *humidity = cJSON_GetObjectItemCaseSensitive(root, "humidity");
    const cJSON *battery = cJSON_GetObjectItemCaseSensitive(root, "battery");
    const cJSON *timestamp = cJSON_GetObjectItemCaseSensitive(root, "timestamp");

    if (!cJSON_IsString(device_id) || device_id->valuestring == NULL) {
        fprintf(stderr, "Missing or bad 'device_id'\n");
        cJSON_Delete(root);
        return false;
    }

    size_t id_len = strlen(device_id->valuestring);
    if (id_len == 0 || id_len >= sizeof(out->device_id)) {
        fprintf(stderr, "Invalid 'device_id' length\n");
        cJSON_Delete(root);
        return false;
    }

    if (!cJSON_IsNumber(temperature) || !isfinite(temperature->valuedouble) ||
        temperature->valuedouble < -100.0 || temperature->valuedouble > 200.0) {
        fprintf(stderr, "Bad 'temperature' value\n");
        cJSON_Delete(root);
        return false;
    }

    if (!cJSON_IsNumber(humidity) || !isfinite(humidity->valuedouble) ||
        humidity->valuedouble < 0.0 || humidity->valuedouble > 100.0) {
        fprintf(stderr, "Bad 'humidity' value\n");
        cJSON_Delete(root);
        return false;
    }

    if (!cJSON_IsNumber(battery) || !isfinite(battery->valuedouble) ||
        battery->valuedouble < 0.0 || battery->valuedouble > 100.0) {
        fprintf(stderr, "Bad 'battery' value\n");
        cJSON_Delete(root);
        return false;
    }

    if (!cJSON_IsNumber(timestamp) || !isfinite(timestamp->valuedouble) ||
        timestamp->valuedouble <= 0.0) {
        fprintf(stderr, "Bad 'timestamp' value\n");
        cJSON_Delete(root);
        return false;
    }

    memcpy(out->device_id, device_id->valuestring, id_len + 1);
    out->temperature = temperature->valuedouble;
    out->humidity = humidity->valuedouble;
    out->battery = (int)lround(battery->valuedouble);
    out->time = (time_t)timestamp->valuedouble;

    cJSON_Delete(root);
    return true;
}