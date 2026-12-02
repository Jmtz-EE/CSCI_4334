#include "process.h"
#include "scheduler.h"
#include "sched_ops.h"
#include "proc_ops.h"
#include "sync.h"
#include <stdio.h>
#include <stdlib.h>

// Create a new process
PCB* create_process(int pid, double arrival_time, int priority, const double* bursts, int num_bursts,
                    Scheduler *scheduler) {
    PCB* process = (PCB*)malloc(sizeof(PCB));
    if (process == NULL) {
        perror("Failed to allocate memory for process");
        return NULL;
    }

    // Initialize process attributes
    process->pid = pid;
    process->arrival_time = arrival_time;
    process->priority = priority;
    process->run_priority = priority;

    process->bursts = bursts;
    process->num_bursts = num_bursts;
    process->current_burst = 0;
    process->service_time = 0;
    process->io_time = 0;
    for (int i = 0; i < num_bursts; i++) {
        if (i % 2 == 0) {
            process->service_time += bursts[i];
        } else {
            process->io_time += bursts[i];
        }
    }

    process->remaining_time = bursts[0];
    process->io_done_time = 0;
    process->slice_used = 0;
    process->ready_since = arrival_time;

    process->first_run_time = -1;
    process->completion_time = 0;
    process->turnaround_time = 0;
    process->waiting_time = 0;
    process->response_time = 0;
    process->scheduler = scheduler;

    process->state = PROCESS_NEW;
    process->next = NULL;

    // Initialize function pointers
    process->wait_for_cpu = process_wait_for_cpu;
    process->release_cpu = process_release_cpu;
    process->cleanup = process_cleanup;
    process->enter_ready_queue = process_enter_ready_queue;

    // Initialize process semaphore (initially blocked)
    sync_sem_init(&process->process_sem, 0);

    return process;
}

// The CPU burst finished and an I/O burst follows: block until the I/O device is done
static void start_io(PCB* process) {
    // TODO (Task 5): bursts[current_burst] is now the I/O burst. Move the process to
    // PROCESS_WAITING, set io_done_time to the time the I/O burst finishes, and log
    // "P%d starts I/O for %.2f" with scheduler_log.
}

// The last CPU burst finished: record the statistics
static void terminate(PCB* process) {
    Scheduler* scheduler = process->scheduler;

    process->state = PROCESS_TERMINATED;
    process->completion_time = scheduler->get_time(scheduler);
    process->turnaround_time = process->completion_time - process->arrival_time;
    process->waiting_time = process->turnaround_time - process->service_time - process->io_time;
    // TODO (Task 6): compute response_time

    sync_lock(&scheduler->cpu_mutex);
    scheduler->completed_count++;
    sync_unlock(&scheduler->cpu_mutex);

    scheduler_log(scheduler, "P%d completes (turnaround %.2f, waiting %.2f, response %.2f)",
                  process->pid, process->turnaround_time, process->waiting_time, process->response_time);
}

// implementation of the process execution
void* process_execute(void* arg) {
    PCB* process = (PCB*)arg;
    Scheduler* scheduler = process->scheduler;

    // Update process state to READY and add to ready queue
    process->enter_ready_queue(scheduler, process);

    while(1) {
        // Wait until the timer gives this process one tick of CPU time
        process->wait_for_cpu(process);
        if (!scheduler->is_running) {
            break; // The simulation was aborted
        }

        // Execute for the length of the tick
        // TODO (Task 6): record first_run_time the first time the process executes; the tick
        // runs from scheduler->tick_start for scheduler->tick_length
        process->remaining_time -= scheduler->tick_length;
        process->slice_used += scheduler->tick_length;

        if (process->remaining_time <= TIME_EPSILON) {
            process->remaining_time = 0;
            process->current_burst++;
            if (process->current_burst < process->num_bursts) {
                start_io(process);
            } else {
                terminate(process);
            }
        }

        // Read the state before releasing the CPU; afterwards the I/O device may change it
        ProcessState state = process->state;
        process->release_cpu(process);
        if (state == PROCESS_TERMINATED) {
            break;
        }
    }

    return NULL;
}
