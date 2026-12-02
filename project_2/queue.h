#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"
#include <pthread.h>

// Ready Queue structure
typedef struct ReadyQueue {
    PCB* head;                  // Head of the linked list
    PCB* tail;                  // Tail of the linked list
    int size;                   // Number of processes in queue
    pthread_mutex_t mutex;      // Mutex for queue access
} ReadyQueue;

// Ranks a process for dequeue_min/peek_min; the smallest key wins.
typedef double (*QueueKey)(const PCB* process, const void* context);

// Queue operations. Every operation takes the queue mutex itself, so callers must not hold it.
// The queue only links PCBs; it never frees them (the scheduler's process table owns them).
void init_queue(ReadyQueue* queue);
void destroy_queue(ReadyQueue* queue);
void enqueue(ReadyQueue* queue, PCB* process);
PCB* dequeue(ReadyQueue* queue);
PCB* dequeue_min(ReadyQueue* queue, QueueKey key, const void* context);
PCB* peek(ReadyQueue* queue);
PCB* peek_min(ReadyQueue* queue, QueueKey key, const void* context);
int is_empty(ReadyQueue* queue);
void print_queue(ReadyQueue* queue);

#endif // QUEUE_H