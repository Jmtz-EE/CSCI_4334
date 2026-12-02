#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"
#include "queue.h"
#include <pthread.h>
#include <semaphore.h>

// One line of the workload file: arrival time, bursts (CPU, I/O, CPU, ...) and priority
typedef struct {
    double arrival_time;
    int priority;
    double* bursts;
    int num_bursts;
} ProcessData;

// Global scheduler variables
typedef struct Scheduler {
    // Virtual clock. Only the timer thread writes it, once per tick.
    double current_time;          // Global timer
    double tick_start;            // Start of the tick being executed
    double tick_length;           // Length of that tick (at most 1, shorter when an event falls inside it)
    pthread_mutex_t timer_mutex;  // Mutex for timer access

    pthread_mutex_t cpu_mutex;    // Protects current_running_process and completed_count
    PCB* current_running_process; // Process that owns the CPU (including while it is being switched in)
    double switch_remaining;      // Time left in the context switch in progress

    // Tick handshake: the timer posts a "go" semaphore and waits on phase_done before moving on,
    // so every thread finishes its part of a tick before the clock advances.
    sem_t long_term_go;
    sem_t short_term_go;
    sem_t phase_done;
    sem_t admit_done;             // Posted by a new process once it is in the ready queue

    ReadyQueue* ready_queue;       // Queue of ready processes

    // Process data storage
    ProcessData* process_data;    // Array of process data, sorted by arrival time
    int num_processes_to_create;  // Number of processes to create

    // Process table. Owns every PCB; the ready queue only links them.
    PCB** processes;
    int process_count;            // Number of processes created so far
    int completed_count;          // Number of completed processes

    int is_running;               // Flag to control simulation
    int failed;                   // Set when the simulation had to stop because of an error

    // Scheduling algorithm parameters
    const char* algorithm_name;
    double time_quantum;          // For Round Robin
    double switch_cost;           // Time charged for every dispatch
    double aging_interval;        // Priority: waiting this long improves priority by one level (0 = off)
    int verbose;                  // Print one line per tick
    int quiet;                    // Print only the summary

    // CPU accounting
    double busy_time;             // Time spent running processes
    double switch_time;           // Time spent on context switches
    double idle_time;             // Time with nothing to run
    int context_switches;

    // Scheduling policy
    PCB* (*next_process)(struct Scheduler* scheduler);
    int (*should_preempt)(struct Scheduler* scheduler, PCB* running);   // NULL for non-preemptive policies
    const char* preempt_reason;

    // Function pointers for scheduler operations
    int (*init_sched_queue)(struct Scheduler* scheduler);
    void (*destroy_sched_queue)(struct Scheduler* scheduler);
    int (*load_process_data)(const char* filename, struct Scheduler* scheduler);
    int (*create_process)(struct Scheduler* scheduler, int pid, const ProcessData* data);
    void (*context_switch)(struct Scheduler* scheduler, struct PCB* process);
    void (*wait_for_worker)(struct Scheduler* scheduler);
    void (*signal_worker)(struct PCB* process);
    double (*get_time)(struct Scheduler* scheduler);
} Scheduler;

// Create and initialize a new scheduler; returns NULL for an unknown algorithm
Scheduler* create_scheduler(const char* sched_algorithm);

// Ask the scheduler threads to exit
void stop_scheduler(Scheduler* scheduler);

// Functions for the scheduler threads
void* long_term_scheduler(void* arg);
void* short_term_scheduler(void* arg);
void* timer_function(void* arg);

#endif // SCHEDULER_H
