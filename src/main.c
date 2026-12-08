#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mqtt_client.h"

static volatile sig_atomic_t g_stop = 0;

static void print_usage(const char *program) {
    printf("Usage: %s [-H HOST] [-P PORT] [-o FILE] [-h]\n"
           "  -H HOST   MQTT broker hostname or IP (default: localhost)\n"
           "  -P PORT   MQTT broker port (default: 1883)\n"
           "  -o FILE   Optional file for logging messages and alerts\n"
           "  -h        Display this help message\n",
           program);
}

static void handle_sigint(int sig) {
    (void)sig;
    g_stop = 1;
}

int main(int argc, char *argv[]) {
    const char *host = "localhost";
    int port = 1883;
    const char *log_path = NULL;

    int opt;
    while ((opt = getopt(argc, argv, "H:P:o:h")) != -1) {
        switch (opt) {
            case 'H':
                host = optarg;
                break;
            case 'P': {
                char *endptr = NULL;
                long val = strtol(optarg, &endptr, 10);
                if (optarg[0] == '\0' || *endptr != '\0' || val < 1 || val > 65535) {
                    fprintf(stderr, "Invalid port number: %s\n", optarg);
                    return EXIT_FAILURE;
                }
                port = (int)val;
                break;
            }
            case 'o':
                log_path = optarg;
                break;
            case 'h':
                print_usage(argv[0]);
                return EXIT_SUCCESS;
            default:
                print_usage(argv[0]);
                return EXIT_FAILURE;
        }
    }

    FILE *log_file = NULL;
    if (log_path != NULL) {
        log_file = fopen(log_path, "a");
        if (log_file == NULL) {
            perror("Failed to open log file");
            return EXIT_FAILURE;
        }
        printf("Logging to file: %s\n", log_path);
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    if (sigaction(SIGINT, &sa, NULL) != 0) {
        perror("sigaction failed");
        if (log_file != NULL) {
            fclose(log_file);
        }
        return EXIT_FAILURE;
    }

    ProgramContext ctx = {
        .log_file = log_file,
        .topic = "iot/devices/+/telemetry"
    };
    device_list_init(&ctx.devices);

    printf("Connecting to %s:%d...\n", host, port);
    struct mosquitto *mosq = mqtt_client_start(host, port, &ctx);
    if (mosq == NULL) {
        device_list_free(&ctx.devices);
        if (log_file != NULL) {
            fclose(log_file);
        }
        return EXIT_FAILURE;
    }

    while (!g_stop) {
        sleep(1);
    }

    printf("\nShutting down...\n");
    mqtt_client_stop(mosq);
    device_list_free(&ctx.devices);

    if (log_file != NULL) {
        fclose(log_file);
    }

    return EXIT_SUCCESS;
}