#include "mqtt_client.h"
#include "alerts.h"
#include "device.h"
#include "parser.h"

#include <stdio.h>

static void on_connect(struct mosquitto *mosq, void *data, int rc) {
    ProgramContext *ctx = (ProgramContext *)data;
    
    if(rc != 0) {
        fprintf(stderr, "Failed to connect to MQTT broker: %s\n", mosquitto_connack_string(rc));
        return;
    }

    printf("Connected to MQTT broker\n");

    int sub_rc = mosquitto_subscribe(mosq, NULL, ctx->topic, 0);
    if(sub_rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "Failed to subscribe to topic %s: %s\n", ctx->topic, mosquitto_strerror(sub_rc));
    }else{
        printf("Subscribed to topic: %s\n", ctx->topic);
    }
}

static void on_disconnect(struct mosquitto *mosq, void *data, int rc) {
    (void)data;
    (void)mosq;

    if(rc != 0) {
        fprintf(stderr, "Unexpected disconnection (rc=%d). Trying to reconnect...\n", rc);
    } else {
        printf("Disconnected from MQTT broker\n");
    }
}

static void on_message(struct mosquitto *mosq, void *data, const struct mosquitto_message *msg) {
    ProgramContext *ctx = (ProgramContext *)data;

    if(ctx == NULL || msg == NULL || msg->payload == NULL || msg->payloadlen <= 0){
        fprintf(stderr, "Received empty message\n");
        return;
    }

    TelemetryData telemetry;
    if(!parse_telemetry((const char *)msg->payload,(size_t)msg->payloadlen, &telemetry)){
        fprintf(stderr, "Ignoring invalid message on topic: %s\n", msg->topic);
        return;
    }

    device_list_update(&ctx->devices, &telemetry);
    device_display(&telemetry, ctx->log_file);
    alerts_check_and_publish(mosq, &telemetry, ctx->log_file);
}

struct mosquitto *mqtt_client_start(const char *host, int port, ProgramContext *ctx) {
    mosquitto_lib_init();

    struct mosquitto *mosq = mosquitto_new("iot_monitor", true, ctx);
    if (mosq == NULL) {
        fprintf(stderr, "Failed to create Mosquitto client.\n");
        mosquitto_lib_cleanup();
        return NULL;
    }

    mosquitto_connect_callback_set(mosq, on_connect);
    mosquitto_disconnect_callback_set(mosq, on_disconnect);
    mosquitto_message_callback_set(mosq, on_message);
    mosquitto_reconnect_delay_set(mosq, 2, 10, false);

    int rc = mosquitto_connect_async(mosq, host, port, 60);
    if (rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "mosquitto_connect_async failed: %s\n", mosquitto_strerror(rc));
        mosquitto_destroy(mosq);
        mosquitto_lib_cleanup();
        return NULL;
    }

    rc = mosquitto_loop_start(mosq);
    if (rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "mosquitto_loop_start failed: %s\n", mosquitto_strerror(rc));
        mosquitto_destroy(mosq);
        mosquitto_lib_cleanup();
        return NULL;
    }

    return mosq;
}

void mqtt_client_stop(struct mosquitto *mosq) {
    if (mosq != NULL) {
        mosquitto_disconnect(mosq);
        if (mosquitto_loop_stop(mosq, false) != MOSQ_ERR_SUCCESS) {
            mosquitto_loop_stop(mosq, true);
        }
        mosquitto_message_callback_set(mosq, NULL);
        mosquitto_destroy(mosq);
    }
    mosquitto_lib_cleanup();
}