#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <mosquitto.h>
#include <stdio.h>

#include "device.h"

typedef struct {
    FILE *log_file;
    const char *topic;
    DeviceList devices;
} ProgramContext;

struct mosquitto *mqtt_client_start(const char *host, int port, ProgramContext *ctx);
void mqtt_client_stop(struct mosquitto *mosq);

#endif // MQTT_CLIENT_H