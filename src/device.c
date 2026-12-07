#include "device.h"

#include <stdlib.h>
#include <string.h>

void device_list_init(DeviceList *list) {
    if (list == NULL) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void device_list_free(DeviceList *list) {
    if (list == NULL) {
        return;
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

bool device_list_update(DeviceList *list, const TelemetryData *data) {
    if (list == NULL || data == NULL) {
        return false;
    }

    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->items[i].device_id, data->device_id) == 0) {
            list->items[i].temperature = data->temperature;
            list->items[i].humidity = data->humidity;
            list->items[i].battery = data->battery;
            list->items[i].last_timestamp = data->timestamp;
            return true;
        }
    }

    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 8 : list->capacity * 2;
        Device *new_items = realloc(list->items, new_cap * sizeof(Device));
        if (new_items == NULL) {
            fprintf(stderr, "Mem allocation failed\n");
            return false;
        }
        list->items = new_items;
        list->capacity = new_cap;
    }

    Device *d = &list->items[list->count];
    memcpy(d->device_id, data->device_id, sizeof(d->device_id));
    d->temperature = data->temperature;
    d->humidity = data->humidity;
    d->battery = data->battery;
    d->last_timestamp = data->timestamp;
    list->count++;

    return true;
}

void device_display(const TelemetryData *data, FILE *log_file) {
    if (data == NULL) {
        return;
    }

    char time_str[16] = "--:--:--";
    struct tm tm_buf;
    if (localtime_r(&data->timestamp, &tm_buf) != NULL) {
        strftime(time_str, sizeof(time_str), "%H:%M:%S", &tm_buf);
    }

    printf("[%s] Device: %s\n"
           "Temperature: %.1f C\n"
           "Humidity:    %.1f %%\n"
           "Battery:     %d %%\n\n",
           time_str,
           data->device_id,
           data->temperature,
           data->humidity,
           data->battery);

    if (log_file != NULL) {
        fprintf(log_file,
                "[%s] Device: %s | Temp: %.1f C | Humidity: %.1f %% | Battery: %d %%\n",
                time_str,
                data->device_id,
                data->temperature,
                data->humidity,
                data->battery);
        fflush(log_file);
    }
}