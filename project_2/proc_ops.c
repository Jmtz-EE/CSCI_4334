#include "process.h"
#include "scheduler.h"
#include "sched_ops.h"
#include "sync.h"
#include <stdio.h>
#include <stdlib.h>

// implementation of process requesting the cpu
void process_wait_for_cpu(PCB *process){
    // Wait on process semaphore until signaled by the timer
    sync_wait(&process->process_sem);
}

// implementation of process releasing the cpu
void process_release_cpu(PCB *process){
    // Tell the timer this tick is finished
    sync_post(&process->scheduler->phase_done);
}

// implementation of the process enter ready queue for the first time
void process_enter_ready_queue(Scheduler* scheduler, PCB* process){
    process->state = PROCESS_READY;
    process->ready_since = scheduler->get_time(scheduler);
    enqueue(scheduler->ready_queue, process);

    if (process->io_time > 0 || process->priority != 0) {
        scheduler_log(scheduler, "P%d arrives (CPU %.2f in %d bursts, I/O %.2f, priority %d)",
                      process->pid, process->service_time, (process->num_bursts + 1) / 2,
                      process->io_time, process->priority);
    } else {
        scheduler_log(scheduler, "P%d arrives (service %.2f)", process->pid, process->service_time);
    }

    // Tell the long-term scheduler the admission is complete
    sync_post(&scheduler->admit_done);
}

// Process cleanup function to free resources; called once the process thread has been joined
void process_cleanup(PCB* process) {
    sync_sem_destroy(&process->process_sem);
}