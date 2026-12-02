#ifndef PROCESS_H
#define PROCESS_H

#include <pthread.h>
#include <semaphore.h>

// Two times closer than this are treated as equal (times are doubles so that
// fractional service times such as those in processes_float.txt are exact enough).
#define TIME_EPSILON 1e-9

// Forward declarations
struct PCB;
struct Scheduler;
struct ReadyQueue;

// Process states
typedef enum {
    PROCESS_NEW,
    PROCESS_READY,
    PROCESS_RUNNING,
    PROCESS_WAITING,            // Blocked on an I/O burst
    PROCESS_TERMINATED
} ProcessState;

// Process Control Block (PCB)
typedef struct PCB {
    int pid;                    // Process ID
    double arrival_time;        // Time when process should enter system
    int priority;               // Base priority, lower number = more important
    double run_priority;        // Aged priority the process was dispatched with; kept until it leaves the CPU

    // Bursts alternate CPU, I/O, CPU, ... and always start and end with a CPU burst.
    // Even indices are CPU bursts, odd indices are I/O bursts.
    const double* bursts;
    int num_bursts;
    int current_burst;          // Index of the burst in progress
    double service_time;        // Total CPU time over all CPU bursts
    double io_time;             // Total time over all I/O bursts

    double remaining_time;      // Remaining time in the current CPU burst
    double io_done_time;        // When the current I/O burst completes (WAITING only)
    double slice_used;          // CPU time used in the current Round Robin quantum
    double ready_since;         // When the process last entered the ready queue (for aging)

    double first_run_time;      // First time the process executed on the CPU, -1 before that
    double completion_time;     // Time when process completes
    double turnaround_time;     // Time in system (completion - arrival)
    double waiting_time;        // Time not spent on the CPU or doing I/O
    double response_time;       // First run - arrival

    ProcessState state;         // Current state of the process
    pthread_t thread;           // Thread ID of the process
    sem_t process_sem;          // Posted once for every tick in which this process holds the CPU

    // Function pointers for process operations, the names below should be the only ones you use during process execution
    void (*enter_ready_queue)(struct Scheduler* scheduler, struct PCB* process);    // Function to enter the ready queue for the first time
    void (*wait_for_cpu)(struct PCB* process);                                      // Function to wait for the next tick of CPU time
    void (*release_cpu) (struct PCB* process);                                      // Function to report that the tick is finished
    void (*cleanup) (struct PCB* process);                                          // Function to clean up resources

    struct Scheduler* scheduler;    // Pointer to the scheduler
    struct PCB* next;               // Pointer to next process in queue
} PCB;

// Function to create a new process
PCB* create_process(int pid, double arrival_time, int priority, const double* bursts, int num_bursts,
                    struct Scheduler* scheduler);

// Function for the process vCPU
void* process_execute(void* arg);

#endif // PROCESS_H
