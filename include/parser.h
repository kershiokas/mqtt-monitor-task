#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define DEVICE_ID_MAX_LEN 64

typedef struct {
    char device_id[DEVICE_ID_MAX_LEN];
    double temperature;
    double humidity;
    int battery;

    time_t time;
} TelemetryData;

bool parse_telemetry(const char *payload, size_t payload_len, TelemetryData *out);

#endif // PARSER_H