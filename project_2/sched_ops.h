#ifndef SCHEDULER_OPS_H
#define SCHEDULER_OPS_H

#include "scheduler.h"

// The scheduler functions
int scheduler_init(Scheduler* scheduler);
void scheduler_destroy(Scheduler* scheduler);
int scheduler_load_data(const char* filename, Scheduler* scheduler);
int scheduler_create_process(Scheduler* scheduler, int pid, const ProcessData* data);
void scheduler_signal_worker(PCB *process);
void scheduler_context_switch(Scheduler* scheduler, PCB* process);
void scheduler_wait_for_worker(Scheduler* scheduler);
double scheduler_get_time(Scheduler* scheduler);

// Scheduling policies: how to pick the next process, and when to take the CPU away
PCB* scheduler_next_process_fifo(Scheduler* scheduler);
PCB* scheduler_next_process_rr(Scheduler* scheduler);
PCB* scheduler_next_process_spn(Scheduler* scheduler);
PCB* scheduler_next_process_priority(Scheduler* scheduler);
int scheduler_should_preempt_rr(Scheduler* scheduler, PCB* running);
int scheduler_should_preempt_srtf(Scheduler* scheduler, PCB* running);
int scheduler_should_preempt_priority(Scheduler* scheduler, PCB* running);

// Print "[time] message" unless the scheduler is quiet
void scheduler_log(Scheduler* scheduler, const char* format, ...)
    __attribute__((format(printf, 2, 3)));

// Print per-process results and the summary metrics
void scheduler_print_report(Scheduler* scheduler);

#endif // SCHEDULER_OPS_H
