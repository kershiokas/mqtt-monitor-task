#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>

#include "parser.h"

typedef struct {
    char device_id[DEVICE_ID_MAX_LEN];
    double temperature;
    double humidity;
    int battery;
    time_t last_timestamp;
} Device;

typedef struct {
    Device *items;
    size_t count;
    size_t capacity;
} DeviceList;

void device_list_init(DeviceList *list);
void device_list_free(DeviceList *list);
bool device_list_update(DeviceList *list, const TelemetryData *data);
void device_display(const TelemetryData *data, FILE *log_file);

#endif // DEVICE_H