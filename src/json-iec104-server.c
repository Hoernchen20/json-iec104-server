#include <errno.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "cs104_slave.h"

#include "datamodel.h"
#include "iec_server.h"
#include "integrated_totals.h"
#include "json_input.h"
#include "monitoring.h"
#include "output.h"

#define INPUT_LINE_SIZE (1000)

static atomic_bool running = true;

static void shutdown_signal_handler(int signal_id)
{
    running = false;
}

/* Shut down cleanly on Ctrl-C and on SIGTERM (kill, systemd, Node-RED).
 * No SA_RESTART: a blocking fgets() must return so the loop sees running == false. */
static void install_signal_handlers(void)
{
    struct sigaction sa = { .sa_handler = shutdown_signal_handler };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

typedef enum {
    READ_LINE_OK,
    READ_LINE_RETRY,
    READ_LINE_END
} ReadLineResult;

static ReadLineResult read_line(char *buffer, int size)
{
    if (fgets(buffer, size, stdin) != NULL) {
        return READ_LINE_OK;
    }

    if (feof(stdin)) {
        output_info("stdin closed, shutdown server");
        return READ_LINE_END;
    }

    if (errno == EINTR) {
        /* interrupted by a signal; re-check running */
        clearerr(stdin);
        return READ_LINE_RETRY;
    }

    output_error("get input string failed, shutdown server");
    return READ_LINE_END;
}

static void process_input(CS104_Slave slave)
{
    char line[INPUT_LINE_SIZE];

    while (running) {
        ReadLineResult read_result = read_line(line, sizeof(line));
        if (read_result == READ_LINE_END) {
            break;
        }
        if (read_result == READ_LINE_RETRY) {
            continue;
        }

        DataMessage message;
        switch (json_input_parse(line, &message)) {
        case JSON_INPUT_DATA:
            monitoring_handle_message(slave, &message);
            break;
        case JSON_INPUT_SHUTDOWN:
            running = false;
            output_info("shutdown server");
            break;
        case JSON_INPUT_IGNORED:
        case JSON_INPUT_INVALID:
            break;
        }
    }

    running = false;
}

int main(int argc, char **argv)
{
    /* line buffered, so every JSON line reaches the consumer immediately;
     * must be set before the first output */
    setvbuf(stdout, NULL, _IOLBF, 1024);
    install_signal_handlers();

    datamodel_init();

    CS104_Slave slave = iec_server_create();
    if (slave == NULL) {
        output_error("server creation failed");
        return EXIT_FAILURE;
    }

    CS104_Slave_start(slave);

    if (CS104_Slave_isRunning(slave)) {
        output_info("server start successed");

        IntegratedTotalsTask integrated_totals;
        if (!integrated_totals_start(&integrated_totals, slave, &running)) {
            output_error("integrated totals thread creating failed");
        }

        process_input(slave);

        /* wait for the thread before the slave it uses is destroyed */
        integrated_totals_join(&integrated_totals);
    } else {
        output_error("server start failed");
    }

    CS104_Slave_stop(slave);
    CS104_Slave_destroy(slave);

    return EXIT_SUCCESS;
}
