#define _POSIX_C_SOURCE 200809L
#include "sched_ops.h"
#include "proc_ops.h"
#include "sync.h"
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// implementation of scheduler initialization
int scheduler_init(Scheduler* scheduler) {
    scheduler->ready_queue = (ReadyQueue*)malloc(sizeof(ReadyQueue));
    if (scheduler->ready_queue == NULL) {
        perror("Failed to allocate memory for ready queue");
        return -1;
    }
    init_queue(scheduler->ready_queue);

    scheduler->current_time = 0;
    scheduler->tick_start = 0;
    scheduler->tick_length = 0;
    sync_mutex_init(&scheduler->timer_mutex);

    sync_mutex_init(&scheduler->cpu_mutex);
    scheduler->current_running_process = NULL; // No process is running initially
    scheduler->switch_remaining = 0;

    sync_sem_init(&scheduler->long_term_go, 0);
    sync_sem_init(&scheduler->short_term_go, 0);
    sync_sem_init(&scheduler->phase_done, 0);
    sync_sem_init(&scheduler->admit_done, 0);

    scheduler->process_data = NULL;
    scheduler->num_processes_to_create = 0;
    scheduler->processes = NULL;
    scheduler->process_count = 0;
    scheduler->completed_count = 0;
    scheduler->is_running = 1;
    scheduler->failed = 0;

    // Default time quantum for round robin
    scheduler->time_quantum = 2;
    scheduler->switch_cost = 0;
    scheduler->aging_interval = 0;
    scheduler->verbose = 0;
    scheduler->quiet = 0;

    scheduler->busy_time = 0;
    scheduler->switch_time = 0;
    scheduler->idle_time = 0;
    scheduler->context_switches = 0;
    return 0;
}

// implementation of scheduler destruction. The scheduler threads must already be joined.
void scheduler_destroy(Scheduler* scheduler) {
    scheduler->is_running = 0;

    for (int i = 0; i < scheduler->process_count; i++) {
        PCB* process = scheduler->processes[i];
        // A process still blocked in wait_for_cpu sees is_running == 0 and exits
        if (process->state != PROCESS_TERMINATED) {
            scheduler->signal_worker(process);
        }
        sync_join(process->thread);
        process->cleanup(process);
        free(process);
    }
    free(scheduler->processes);
    scheduler->processes = NULL;

    for (int i = 0; i < scheduler->num_processes_to_create; i++) {
        free(scheduler->process_data[i].bursts);
    }
    free(scheduler->process_data);
    scheduler->process_data = NULL;

    destroy_queue(scheduler->ready_queue);
    free(scheduler->ready_queue);
    scheduler->ready_queue = NULL;

    sync_mutex_destroy(&scheduler->timer_mutex);
    sync_mutex_destroy(&scheduler->cpu_mutex);
    sync_sem_destroy(&scheduler->long_term_go);
    sync_sem_destroy(&scheduler->short_term_go);
    sync_sem_destroy(&scheduler->phase_done);
    sync_sem_destroy(&scheduler->admit_done);
}

// implementation of process creation; returns once the process is in the ready queue
int scheduler_create_process(Scheduler* scheduler, int pid, const ProcessData* data) {
    PCB* process = create_process(pid, data->arrival_time, data->priority,
                                  data->bursts, data->num_bursts, scheduler);
    if (process == NULL) {
        return -1;
    }

    // Create a thread for this process
    int err = pthread_create(&process->thread, NULL, process_execute, process);
    if (err != 0) {
        fprintf(stderr, "Error creating thread for process %d: %s\n", pid, strerror(err));
        process->cleanup(process);
        free(process);
        return -1;
    }

    scheduler->processes[scheduler->process_count++] = process;

    // Wait until the process has entered the ready queue so that arrivals keep file order
    sync_wait(&scheduler->admit_done);
    return 0;
}

static void input_error(const char* filename, int line_number, const char* format, ...)
    __attribute__((format(printf, 3, 4)));

static void input_error(const char* filename, int line_number, const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "%s:%d: ", filename, line_number);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
}

static int parse_double(const char* token, double* value) {
    char* end;
    errno = 0;
    double parsed = strtod(token, &end);
    if (end == token || *end != '\0' || errno == ERANGE || !isfinite(parsed)) {
        return -1;
    }
    *value = parsed;
    return 0;
}

static int parse_int(const char* token, int* value) {
    char* end;
    errno = 0;
    long parsed = strtol(token, &end, 10);
    if (end == token || *end != '\0' || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
        return -1;
    }
    *value = (int)parsed;
    return 0;
}

// Parse "<arrival> <cpu> [<io> <cpu> ...] [p=<priority>]".
// Returns 1 for a process, 0 for a blank or comment-only line, -1 on error.
static int parse_line(char* line, const char* filename, int line_number, ProcessData* record) {
    const char* separators = " \t\r\n";
    char* save = NULL;

    char* comment = strchr(line, '#');
    if (comment != NULL) {
        *comment = '\0';
    }

    char* token = strtok_r(line, separators, &save);
    if (token == NULL) {
        return 0;
    }

    record->priority = 0;
    record->bursts = NULL;
    record->num_bursts = 0;

    if (parse_double(token, &record->arrival_time) != 0 || record->arrival_time < 0) {
        input_error(filename, line_number, "arrival time '%s' is not a non-negative number", token);
        return -1;
    }

    int capacity = 0;
    int has_priority = 0;
    while ((token = strtok_r(NULL, separators, &save)) != NULL) {
        if (strncmp(token, "p=", 2) == 0) {
            if (has_priority) {
                input_error(filename, line_number, "priority given more than once");
                goto fail;
            }
            if (parse_int(token + 2, &record->priority) != 0 || record->priority < 0) {
                input_error(filename, line_number, "priority '%s' is not a non-negative integer", token + 2);
                goto fail;
            }
            has_priority = 1;
            continue;
        }

        double burst;
        if (parse_double(token, &burst) != 0 || burst <= 0) {
            input_error(filename, line_number, "burst '%s' is not a positive number", token);
            goto fail;
        }

        if (record->num_bursts == capacity) {
            capacity = capacity ? capacity * 2 : 4;
            double* bursts = realloc(record->bursts, capacity * sizeof(double));
            if (bursts == NULL) {
                perror("Failed to allocate memory for bursts");
                goto fail;
            }
            record->bursts = bursts;
        }
        record->bursts[record->num_bursts++] = burst;
    }

    if (record->num_bursts == 0) {
        input_error(filename, line_number, "missing service time");
        goto fail;
    }
    if (record->num_bursts % 2 == 0) {
        input_error(filename, line_number,
                    "bursts must alternate CPU and I/O and end with a CPU burst (found %d bursts)",
                    record->num_bursts);
        goto fail;
    }
    return 1;

fail:
    free(record->bursts);
    record->bursts = NULL;
    return -1;
}

// implementation of process data loading
int scheduler_load_data(const char* filename, Scheduler* scheduler) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "Error opening process data file '%s': %s\n", filename, strerror(errno));
        return -1;
    }

    ProcessData* process_data = NULL;
    int count = 0;
    int capacity = 0;
    int status = 0;

    char* line = NULL;
    size_t line_capacity = 0;
    int line_number = 0;

    while (getline(&line, &line_capacity, file) != -1) {
        line_number++;

        ProcessData record;
        int parsed = parse_line(line, filename, line_number, &record);
        if (parsed < 0) {
            status = -1;
            break;
        }
        if (parsed == 0) {
            continue;
        }

        if (count > 0 && record.arrival_time < process_data[count - 1].arrival_time) {
            input_error(filename, line_number,
                        "arrival time %g is earlier than the previous process (%g); sort the file by arrival time",
                        record.arrival_time, process_data[count - 1].arrival_time);
            free(record.bursts);
            status = -1;
            break;
        }

        if (count == capacity) {
            capacity = capacity ? capacity * 2 : 16;
            ProcessData* grown = realloc(process_data, capacity * sizeof(ProcessData));
            if (grown == NULL) {
                perror("Failed to allocate memory for process data");
                free(record.bursts);
                status = -1;
                break;
            }
            process_data = grown;
        }
        process_data[count++] = record;
    }

    if (status == 0 && ferror(file)) {
        fprintf(stderr, "Error reading '%s'\n", filename);
        status = -1;
    }
    free(line);
    fclose(file);

    if (status == 0 && count == 0) {
        fprintf(stderr, "%s: no processes found\n", filename);
        status = -1;
    }

    PCB** processes = NULL;
    if (status == 0) {
        processes = calloc(count, sizeof(PCB*));
        if (processes == NULL) {
            perror("Failed to allocate memory for the process table");
            status = -1;
        }
    }

    if (status != 0) {
        for (int i = 0; i < count; i++) {
            free(process_data[i].bursts);
        }
        free(process_data);
        return -1;
    }

    // Store process data in scheduler
    scheduler->process_data = process_data;
    scheduler->num_processes_to_create = count;
    scheduler->processes = processes;
    return 0;
}

// implementation of signal worker
void scheduler_signal_worker(PCB *process){
    sync_post(&process->process_sem);
}

// implementation of wait for worker
void scheduler_wait_for_worker(Scheduler *scheduler){
    sync_wait(&scheduler->phase_done);
}

// implementation of the scheduler context switch; process may be NULL to leave the CPU idle
void scheduler_context_switch(Scheduler *scheduler, PCB* process){
    sync_lock(&scheduler->cpu_mutex);
    PCB* previous = scheduler->current_running_process;
    scheduler->current_running_process = process;
    sync_unlock(&scheduler->cpu_mutex);

    // Put a preempted process back in the ready queue (a finished or blocked one stays out)
    if (previous != NULL && previous->state == PROCESS_RUNNING) {
        previous->state = PROCESS_READY;
        previous->ready_since = scheduler->get_time(scheduler);
        enqueue(scheduler->ready_queue, previous);
    }

    if (process == NULL) {
        return;
    }

    process->state = PROCESS_RUNNING;
    process->slice_used = 0;
    // TODO (Task 4): every dispatch starts a context switch that lasts switch_cost
    scheduler->switch_remaining = 0;
    scheduler->context_switches++;

    if (scheduler->switch_cost > 0) {
        scheduler_log(scheduler, "P%d dispatched (remaining %.2f, switch takes %.2f)",
                      process->pid, process->remaining_time, scheduler->switch_cost);
    } else {
        scheduler_log(scheduler, "P%d dispatched (remaining %.2f)", process->pid, process->remaining_time);
    }
}

// getter for the global time
double scheduler_get_time(Scheduler *scheduler){
    sync_lock(&scheduler->timer_mutex);
    double current_time = scheduler->current_time;
    sync_unlock(&scheduler->timer_mutex);
    return current_time;
}

// implementation of scheduler algorithm FIFO
PCB* scheduler_next_process_fifo(Scheduler *scheduler){
    return dequeue(scheduler->ready_queue);
}

// implementation of scheduler algorithm RR: the head of the queue; the quantum is
// enforced by scheduler_should_preempt_rr
PCB* scheduler_next_process_rr(Scheduler *scheduler){
    // TODO (Task 1): return the process at the head of the ready queue
    return NULL;
}

// implementation of scheduler algorithms SPN and SRTF: the shortest current CPU burst
PCB* scheduler_next_process_spn(Scheduler *scheduler){
    // TODO (Task 2): remove and return the ready process with the least remaining time in its
    // current CPU burst. Write a QueueKey function (see queue.h) and pass it to dequeue_min.
    return NULL;
}

// The time and aging interval a QueueKey needs to compute aged priorities
typedef struct {
    double now;
    double aging_interval;
} AgingContext;

// Priority after aging: every aging_interval spent in the ready queue improves it by one level
static double aged_priority(const PCB* process, const void* context) {
    // TODO (Task 7, extra credit): context points to an AgingContext. Return the aged priority
    // from the README: the base priority minus one level per full aging_interval waited since
    // ready_since, never below 0. With aging_interval 0 there is no aging.
    return process->priority;
}

// implementation of scheduler algorithm Priority: the lowest aged priority number
PCB* scheduler_next_process_priority(Scheduler *scheduler){
    // TODO (Task 7, extra credit): remove and return the ready process with the lowest
    // aged_priority (use dequeue_min with an AgingContext), and store its aged priority in
    // run_priority
    return NULL;
}

// Round Robin preemption: 1 if the running process must give up the CPU now
int scheduler_should_preempt_rr(Scheduler* scheduler, PCB* running) {
    // TODO (Task 1): return 1 if running has used a full quantum (slice_used vs. time_quantum,
    // compared with TIME_EPSILON) and another process is ready. If the quantum is used up but the
    // ready queue is empty, the process keeps the CPU: reset slice_used and return 0.
    return 0;
}

// SRTF preemption: 1 if a ready process has strictly less remaining time than the running one
int scheduler_should_preempt_srtf(Scheduler* scheduler, PCB* running) {
    // TODO (Task 3): use peek_min (not dequeue_min) to find the ready process with the least
    // remaining time, and return 1 only if it is shorter than running by more than TIME_EPSILON
    return 0;
}

// Priority preemption: 1 if a ready process has a strictly better aged priority
int scheduler_should_preempt_priority(Scheduler* scheduler, PCB* running) {
    // TODO (Task 7, extra credit): return 1 if the ready process with the lowest aged priority
    // (peek_min) is lower than running->run_priority by more than TIME_EPSILON
    return 0;
}

void scheduler_log(Scheduler* scheduler, const char* format, ...) {
    if (scheduler->quiet) {
        return;
    }

    va_list args;
    va_start(args, format);
    flockfile(stdout);
    printf("[%8.2f] ", scheduler->get_time(scheduler));
    vprintf(format, args);
    printf("\n");
    funlockfile(stdout);
    va_end(args);
}

void scheduler_print_report(Scheduler* scheduler) {
    int count = scheduler->process_count;
    double total_turnaround = 0, total_waiting = 0, total_response = 0, total_normalized = 0;

    if (!scheduler->quiet) {
        printf("\n%4s %9s %9s %9s %9s %9s %10s %9s %9s\n",
               "PID", "Arrival", "CPU", "I/O", "FirstRun", "Finish", "Turnaround", "Waiting", "Response");
    }

    for (int i = 0; i < count; i++) {
        PCB* p = scheduler->processes[i];
        total_turnaround += p->turnaround_time;
        total_waiting += p->waiting_time;
        total_response += p->response_time;
        total_normalized += p->turnaround_time / p->service_time;
        if (!scheduler->quiet) {
            printf("%4d %9.2f %9.2f %9.2f %9.2f %9.2f %10.2f %9.2f %9.2f\n",
                   p->pid, p->arrival_time, p->service_time, p->io_time, p->first_run_time,
                   p->completion_time, p->turnaround_time, p->waiting_time, p->response_time);
        }
    }

    double total_time = scheduler->get_time(scheduler);
    // TODO (Task 6): compute these from the process table and the CPU accounting, using the
    // formulas in the README. Utilization is a percentage of total_time.
    double average_response = 0;
    double average_normalized = 0;
    double utilization = 0;
    double throughput = 0;

    printf("\nAlgorithm: %s", scheduler->algorithm_name);
    if (scheduler->should_preempt == scheduler_should_preempt_rr) {
        printf(", quantum %.2f", scheduler->time_quantum);
    }
    if (scheduler->next_process == scheduler_next_process_priority) {
        if (scheduler->aging_interval > 0) {
            printf(", aging every %.2f", scheduler->aging_interval);
        } else {
            printf(", no aging");
        }
    }
    printf(", context switch cost %.2f\n", scheduler->switch_cost);

    printf("Processes completed:           %d\n", count);
    printf("Average turnaround time (ATT): %.2f\n", total_turnaround / count);
    printf("Average waiting time (AWT):    %.2f\n", total_waiting / count);
    printf("Average response time:         %.2f\n", average_response);
    printf("Average normalized turnaround: %.2f\n", average_normalized);
    printf("Total time:                    %.2f\n", total_time);
    printf("CPU utilization:               %.2f%% (busy %.2f, switching %.2f, idle %.2f)\n",
           utilization, scheduler->busy_time, scheduler->switch_time, scheduler->idle_time);
    printf("Context switches:              %d\n", scheduler->context_switches);
    printf("Throughput:                    %.4f processes per time unit\n", throughput);
}
