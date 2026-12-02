/*
 * Producer-Consumer Problem with Pthreads
 * --------------------------------------
 *
 * In this assignment, you will implement a solution to the classic Producer-Consumer problem
 * using Pthreads. The problem involves two types of threads: producers and consumers.
 *
 * Problem Description:
 * - Producers generate items and place them in a shared buffer
 * - Consumers remove items from the buffer
 * - The buffer has a fixed size
 * - Producers must wait if the buffer is full
 * - Consumers must wait if the buffer is empty
 *
 * Your Task:
 * 1. Implement the missing code in the producer and consumer functions
 * 2. Use semaphores to ensure thread synchronization
 * 3. Make sure to handle the buffer access correctly
 * 4. Ensure no deadlocks occur
 *
 * Requirements:
 * - Use semaphores for synchronization
 * - Implement proper error handling
 * - Make sure the buffer access is thread-safe
 * - The program should run indefinitely until interrupted
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define BUFFER_SIZE 5
#define NUM_PRODUCERS 3
#define NUM_CONSUMERS 2

// Buffer structure
typedef struct {
    int items[BUFFER_SIZE];
    int in;
    int out;
    sem_t mutex;      // For mutual exclusion
    sem_t empty;      // Counts empty slots
    sem_t full;       // Counts full slots
} Buffer;

Buffer buffer;

// Producer function
void* producer(void* arg) {
    int id = *(int*)arg;
    int item;
    
    while (1) {
        // Generate random item
        item = rand() % 100 + 1;
        printf("Producer %d producing: %d\n", id, item);
        
        // TODO: Implement the put operation
        // Hint: Use semaphores to ensure proper synchronization
        // 1. Wait for empty slot
        sem_wait(&buffer.empty); //My note int sem_wait(sem_t *sem) to lock a semaphore or wait
        // 2. Get mutex
        sem_wait(&buffer.mutex);
        // 3. Add item to buffer (put)
        buffer.items[buffer.in] = item; 
        buffer.in = (buffer.in + 1) % BUFFER_SIZE;  
        // 4. Release mutex
        sem_post(&buffer.mutex); 
        // 5. Signal full slot
        sem_post(&buffer.full); 
        
        usleep(rand() % 1000000); // Random sleep between 0-1 second
    }
    
    return NULL;
}

// Consumer function
void* consumer(void* arg) {
    int id = *(int*)arg;
    int item;
    
    while (1) {
        // TODO: Implement the get operation
        // Hint: Use semaphores to ensure proper synchronization
        // 1. Wait for full slot
        sem_wait(&buffer.full); //same idea here 
        // 2. Get mutex
        sem_wait(&buffer.mutex); 
        // 3. Remove item from buffer (get)
        item = buffer.items[buffer.out]; 
        buffer.out = (buffer.out + 1) % BUFFER_SIZE; 
        // 4. Release mutex
        sem_post(&buffer.mutex); //misconception on my part sem_t *h or &h 
        // 5. Signal empty slot
        sem_post(&buffer.empty); 
        
        printf("Consumer %d consuming: %d\n", id, item);
        usleep(rand() % 1000000); // Random sleep between 0-1 second
    }
    
    return NULL;
}

int main() {
    pthread_t producers[NUM_PRODUCERS];
    pthread_t consumers[NUM_CONSUMERS];
    int producer_ids[NUM_PRODUCERS];
    int consumer_ids[NUM_CONSUMERS];
    
    // Initialize random seed
    srand(time(NULL));
    
    // Initialize buffer
    buffer.in = 0;
    buffer.out = 0;
    
    // Initialize semaphores
    sem_init(&buffer.mutex, 0, 1);
    sem_init(&buffer.empty, 0, BUFFER_SIZE);
    sem_init(&buffer.full, 0, 0);
    
    // Create producer threads
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        producer_ids[i] = i;
        pthread_create(&producers[i], NULL, producer, &producer_ids[i]);
    }
    
    // Create consumer threads
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        consumer_ids[i] = i;
        pthread_create(&consumers[i], NULL, consumer, &consumer_ids[i]);
    }
    
    // Wait for threads to finish
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(consumers[i], NULL);
    }
    
    // Clean up semaphores
    sem_destroy(&buffer.mutex);
    sem_destroy(&buffer.empty);
    sem_destroy(&buffer.full);
    
    return 0;

} 
