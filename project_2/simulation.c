#include "sched_ops.h"
#include "sync.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char* program) {
    fprintf(stderr,
        "Usage: %s <algorithm> [options] <process_file>\n"
        "\n"
        "Algorithms:\n"
        "  -fifo            First In, First Out\n"
        "  -rr              Round Robin\n"
        "  -spn             Shortest Process Next (non-preemptive)\n"
        "  -srtf            Shortest Remaining Time First (preemptive SPN)\n"
        "  -priority        Preemptive priority, lower number = higher priority\n"
        "\n"
        "Options:\n"
        "  -quantum Q       Round Robin time quantum (default 2)\n"
        "  -switch_cost C   time charged for every context switch (default 0)\n"
        "  -aging A         priority: every A time units in the ready queue raises\n"
        "                   priority by one level (default 0 = no aging)\n"
        "  -v               print the CPU, ready queue and I/O state on every tick\n"
        "  -q               print only the summary\n"
        "\n"
        "Process file: one process per line, \"<arrival> <cpu> [<io> <cpu> ...] [p=<priority>]\"\n",
        program);
}

// Parse the value that follows option argv[*i]; min_exclusive selects > min instead of >= min
static int option_value(int argc, char* argv[], int* i, double min, int min_exclusive, double* value) {
    const char* option = argv[*i];
    if (*i + 1 >= argc) {
        fprintf(stderr, "Option %s needs a value\n", option);
        return -1;
    }

    const char* text = argv[++*i];
    char* end;
    errno = 0;
    double parsed = strtod(text, &end);
    int in_range = min_exclusive ? parsed > min : parsed >= min;
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(parsed) || !in_range) {
        fprintf(stderr, "Invalid value '%s' for %s: expected a number %s %g\n",
                text, option, min_exclusive ? ">" : ">=", min);
        return -1;
    }

    *value = parsed;
    return 0;
}

int main(int argc, char* argv[]) {
    // Simulation parameters
    const char* algorithm = NULL;
    const char* filename = NULL;
    double quantum = 2, switch_cost = 0, aging = 0;
    int has_quantum = 0, has_aging = 0, verbose = 0, quiet = 0;

    for (int i = 1; i < argc; i++) {
        const char* arg = argv[i];
        int status = 0;

        if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) {
            usage(argv[0]);
            return EXIT_SUCCESS;
        } else if (!strcmp(arg, "-quantum")) {
            status = option_value(argc, argv, &i, 0, 1, &quantum);
            has_quantum = 1;
        } else if (!strcmp(arg, "-switch_cost")) {
            status = option_value(argc, argv, &i, 0, 0, &switch_cost);
        } else if (!strcmp(arg, "-aging")) {
            status = option_value(argc, argv, &i, 0, 0, &aging);
            has_aging = 1;
        } else if (!strcmp(arg, "-v")) {
            verbose = 1;
        } else if (!strcmp(arg, "-q")) {
            quiet = 1;
        } else if (arg[0] == '-') {
            if (algorithm != NULL) {
                fprintf(stderr, "Choose one algorithm (got %s and %s)\n", algorithm, arg);
                status = -1;
            }
            algorithm = arg;
        } else {
            if (filename != NULL) {
                fprintf(stderr, "Expected one process file (got %s and %s)\n", filename, arg);
                status = -1;
            }
            filename = arg;
        }

        if (status != 0) {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (algorithm == NULL || filename == NULL) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (verbose && quiet) {
        fprintf(stderr, "-v and -q cannot be combined\n");
        return EXIT_FAILURE;
    }

    // Initialize the scheduler
    Scheduler *scheduler = create_scheduler(algorithm); // check scheduler.c/.h
    if (scheduler == NULL) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (has_quantum && scheduler->should_preempt != scheduler_should_preempt_rr) {
        fprintf(stderr, "Warning: -quantum only applies to -rr and is ignored\n");
    }
    if (has_aging && scheduler->next_process != scheduler_next_process_priority) {
        fprintf(stderr, "Warning: -aging only applies to -priority and is ignored\n");
    }
    scheduler->time_quantum = quantum;
    scheduler->switch_cost = switch_cost;
    scheduler->aging_interval = aging;
    scheduler->verbose = verbose;
    scheduler->quiet = quiet;

    // Load process data
    if (scheduler->load_process_data(filename, scheduler) != 0) {
        fprintf(stderr, "Error loading process data\n");
        scheduler->destroy_sched_queue(scheduler);
        free(scheduler);
        return EXIT_FAILURE;
    }

    // Create scheduler threads. The schedulers wait for the timer, so start them first.
    pthread_t long_term_thread, short_term_thread, timer_thread;
    int started_long_term = 0, started_short_term = 0, started_timer = 0;

    int err = pthread_create(&long_term_thread, NULL, long_term_scheduler, scheduler);
    if (err == 0) {
        started_long_term = 1;
        err = pthread_create(&short_term_thread, NULL, short_term_scheduler, scheduler);
    }
    if (err == 0) {
        started_short_term = 1;
        err = pthread_create(&timer_thread, NULL, timer_function, scheduler);
    }
    if (err == 0) {
        started_timer = 1;
    } else {
        fprintf(stderr, "Error creating scheduler threads: %s\n", strerror(err));
    }

    // Wait for threads to complete
    if (started_timer) {
        sync_join(timer_thread); // pthread_join with built-in error handling
    } else {
        stop_scheduler(scheduler);
        scheduler->failed = 1;
    }
    if (started_long_term) {
        sync_join(long_term_thread);
    }
    if (started_short_term) {
        sync_join(short_term_thread);
    }

    int failed = scheduler->failed;
    if (!failed) {
        scheduler_print_report(scheduler);
    } else {
        fprintf(stderr, "Simulation aborted\n");
    }

    // Clean up resources
    scheduler->destroy_sched_queue(scheduler);
    free(scheduler);

    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}