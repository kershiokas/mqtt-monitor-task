#include "alerts.h"

#include <cjson/cJSON.h>
#include <stdlib.h>
#include <string.h>

static void send_alert(struct mosquitto *mosq, const TelemetryData *data, const char *alert_type, double value, const char *detail, FILE *log_file) {
    printf("WARNING [%s] %s: %s\n", data->device_id, alert_type, detail);
    if (log_file != NULL) {
        fprintf(log_file, "WARNING [%s] %s: %s\n", data->device_id, alert_type, detail);
        fflush(log_file);
    }

    if (mosq == NULL) {
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        fprintf(stderr, "Failed to allocate JSON object\n");
        return;
    }

    if (cJSON_AddStringToObject(root, "device_id", data->device_id) == NULL ||
        cJSON_AddStringToObject(root, "alert", alert_type) == NULL ||
        cJSON_AddNumberToObject(root, "value", value) == NULL ||
        cJSON_AddNumberToObject(root, "timestamp", (double)data->timestamp) == NULL) {
        fprintf(stderr, "Failed to make alert JSON\n");
        cJSON_Delete(root);
        return;
    }

    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload == NULL) {
        fprintf(stderr, "Failed to setup alert JSON\n");
        return;
    }

    char topic[128];
    int topic_len = snprintf(topic, sizeof(topic), "iot/devices/%s/alert", data->device_id);
    if (topic_len < 0 || (size_t)topic_len >= sizeof(topic)) {
        fprintf(stderr, "Alert is too big\n");
        free(payload);
        return;
    }

    int rc = mosquitto_publish(mosq, NULL, topic, (int)strlen(payload), payload, 0, false);
    if (rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "Failed to send alert to %s: %s\n", topic, mosquitto_strerror(rc));
    }

    free(payload);
}

void alerts_check_and_publish(struct mosquitto *mosq, const TelemetryData *data, FILE *log_file) {
    if (data == NULL) {
        return;
    }

    char detail[64];

    if (data->temperature > ALERT_TEMP_THRESHOLD) {
        snprintf(detail, sizeof(detail), "%.1f C (threshold > %.1f C)", data->temperature, ALERT_TEMP_THRESHOLD);
        send_alert(mosq, data, "HIGH_TEMPERATURE", data->temperature, detail, log_file);
    }

    if (data->humidity > ALERT_HUMIDITY_THRESHOLD) {
        snprintf(detail, sizeof(detail), "%.1f %% (threshold > %.1f %%)", data->humidity, ALERT_HUMIDITY_THRESHOLD);
        send_alert(mosq, data, "HIGH_HUMIDITY", data->humidity, detail, log_file);
    }

    if (data->battery < ALERT_BATTERY_THRESHOLD) {
        snprintf(detail, sizeof(detail), "%d %% (threshold < %d %%)", data->battery, ALERT_BATTERY_THRESHOLD);
        send_alert(mosq, data, "LOW_BATTERY", (double)data->battery, detail, log_file);
    }
}