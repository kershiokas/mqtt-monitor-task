#ifndef ALERTS_H
#define ALERTS_H

#include <mosquitto.h>
#include <stdio.h>

#include "parser.h"

#define ALERT_TEMP_THRESHOLD     30.0
#define ALERT_HUMIDITY_THRESHOLD 80.0
#define ALERT_BATTERY_THRESHOLD  20

void alerts_check_and_publish(struct mosquitto *mosq, const TelemetryData *data, FILE *log_file);

#endif // ALERTS_H