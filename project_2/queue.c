#include "queue.h"
#include "sync.h"
#include <stdlib.h>
#include <stdio.h>

// Initialize a new queue
void init_queue(ReadyQueue* queue) {
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    sync_mutex_init(&queue->mutex);
}

// Clean up queue resources
void destroy_queue(ReadyQueue* queue) {
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    sync_mutex_destroy(&queue->mutex);
}

// Add a process to the queue (at the end)
void enqueue(ReadyQueue* queue, PCB* process) {
    sync_lock(&queue->mutex);
    process->next = NULL;

    if (queue->tail == NULL) { // Empty queue
        queue->head = process;
        queue->tail = process;
    } else {
        queue->tail->next = process;
        queue->tail = process;
    }

    queue->size++;
    sync_unlock(&queue->mutex);
}

// Unlink process from the queue; prev is the node before it (NULL for the head).
// The caller must hold the queue mutex.
static void unlink_process(ReadyQueue* queue, PCB* process, PCB* prev) {
    if (prev == NULL) {
        queue->head = process->next;
    } else {
        prev->next = process->next;
    }

    if (queue->tail == process) {
        queue->tail = prev;
    }

    process->next = NULL;
    queue->size--;
}

// Find the process with the smallest key; ties go to the process closest to the head.
// The caller must hold the queue mutex.
static PCB* find_min(ReadyQueue* queue, QueueKey key, const void* context, PCB** min_prev) {
    // TODO (Task 2): walk the list from queue->head and return the PCB with the smallest
    // key(pcb, context), or NULL if the queue is empty. Keep the earlier PCB on a tie: a later
    // one wins only if its key is smaller by more than TIME_EPSILON. If min_prev is not NULL,
    // store the node before the result in *min_prev (NULL when the result is the head).
    if (min_prev != NULL) {
        *min_prev = NULL;
    }
    return NULL;
}

// Remove and return the first process from the queue
PCB* dequeue(ReadyQueue* queue) {
    sync_lock(&queue->mutex);
    PCB* process = queue->head;
    if (process != NULL) {
        unlink_process(queue, process, NULL);
    }
    sync_unlock(&queue->mutex);

    return process;
}

// Remove and return the process with the smallest key
PCB* dequeue_min(ReadyQueue* queue, QueueKey key, const void* context) {
    sync_lock(&queue->mutex);
    PCB* prev = NULL;
    PCB* process = find_min(queue, key, context, &prev);
    if (process != NULL) {
        unlink_process(queue, process, prev);
    }
    sync_unlock(&queue->mutex);

    return process;
}

// Look at the first process without removing it
PCB* peek(ReadyQueue* queue) {
    sync_lock(&queue->mutex);
    PCB* process = queue->head;
    sync_unlock(&queue->mutex);

    return process;
}

// Look at the process with the smallest key without removing it
PCB* peek_min(ReadyQueue* queue, QueueKey key, const void* context) {
    sync_lock(&queue->mutex);
    PCB* process = find_min(queue, key, context, NULL);
    sync_unlock(&queue->mutex);

    return process;
}

// Check if queue is empty
int is_empty(ReadyQueue* queue) {
    sync_lock(&queue->mutex);
    int empty = (queue->size == 0);
    sync_unlock(&queue->mutex);

    return empty;
}

// Print the PIDs in queue order, e.g. "[2 3 5]"
void print_queue(ReadyQueue* queue) {
    sync_lock(&queue->mutex);
    printf("[");
    for (PCB* current = queue->head; current != NULL; current = current->next) {
        printf(current == queue->head ? "%d" : " %d", current->pid);
    }
    printf("]");
    sync_unlock(&queue->mutex);
}
