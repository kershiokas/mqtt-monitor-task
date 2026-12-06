#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "mqtt_client.h"
#include <signal.h>
#include <string.h>

void print_usage(const char *program) {
    printf("Usage: %s [-H HOST] [-P PORT] [-o FILE] [-h]\n"
            " -H HOST (default: localhost)\n"
            " -P PORT (default: 1883)\n"
            " -o FILE (optional log file)\n"
            " -h (display this help message)\n", program
    );
}

static volatile sig_atomic_t g_active = 0;

static void handle_sigint(int sig) {
    (void)sig;
    g_active = 1;
}

int main(int argc, char *argv[]) {
    const char *host = "localhost";
    int port = 1883;
    const char *log_file = NULL;

    int opt;
    while ((opt = getopt(argc, argv, "H:P:o:h")) != -1) {
        switch (opt) {
            case 'H':
                host = optarg;
                break;
            case 'P':{
                char *endptr = NULL;
                long val = strtol(optarg, &endptr, 10);
                if (*endptr != '\0' || val < 1 || val > 65535) {
                    fprintf(stderr, "Invalid port number: %s\n", optarg);
                    return EXIT_FAILURE;
                }
                port = (int)val;
                break;
            }
            case 'o':
                log_file = optarg;
                break;
            case 'h':
                print_usage(argv[0]);
                return EXIT_SUCCESS;
            default:
                print_usage(argv[0]);
                return EXIT_FAILURE;
        }
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = handle_sigint;
        sigaction(SIGINT, &sa, NULL);

        ProgramContext ctx = { .log_file = NULL, .topic = "iot/devices/+/telemetry" };

        struct mosquitto *mosq = mqtt_client_start(host, port, &ctx);
        if(mosq == NULL) {
            return EXIT_FAILURE;
        }

        while (g_active) {
            sleep(1);
        }

        printf("Shutting down...\n");
        mqtt_client_stop(mosq);
        return EXIT_SUCCESS;
    }

    printf("Connecting to %s on port %d\n", host, port);
    if (log_file) {
        printf("Logging to file: %s\n", log_file);
    } else {
        printf("No log file specified.\n");
    }

    return EXIT_SUCCESS;
}