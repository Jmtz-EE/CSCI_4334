/*
 * Readers-Writers Problem with Pthreads
 * ------------------------------------
 *
 * In this assignment, you will implement a solution to the Readers-Writers problem
 * using Pthreads. This is a classic synchronization problem that involves multiple
 * readers and writers accessing a shared resource.
 *
 * Problem Description:
 * - Multiple readers can read simultaneously
 * - Only one writer can write at a time
 * - Readers and writers cannot access the resource simultaneously
 * - Writers have priority over readers
 *
 * Your Task:
 * 1. Implement the missing code in the reader and writer functions
 * 2. Use semaphores to ensure proper synchronization
 * 3. Implement the priority for writers
 * 4. Ensure no starvation occurs
 *
 * Requirements:
 * - Use semaphores for synchronization
 * - Implement proper error handling
 * - Make sure the resource access is thread-safe
 * - The program should run indefinitely until interrupted
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_READERS 5
#define NUM_WRITERS 1

// Shared resource structure
typedef struct {
    int data;
    int reader_count;
    int writer_count;
    sem_t mutex_reader;      // For reader_count access
    sem_t mutex_writer;      // For writer_count access
    sem_t write_lock;        // For writer access
    sem_t read_lock;         // For reader access
    sem_t reader_overflow;   // For stopping all readers after the first
} SharedResource;

SharedResource resource;

// Read a file
int read_file(){
    usleep(rand() % 1000000);           // simulate some work
    return resource.data;               // return resource data
}

// Write to a file
void write_file(int value){
    usleep(rand() % 1000000);           // simulate some work
    resource.data = value;              // set new data value
}

// Reader function
void* reader(void* arg) {
    int id = *(int*)arg;
    int data;
    
    while (1) {
        // TODO: Implement the read operation
        // Hint: Use semaphores to ensure proper synchronization
        // 1. Wait for reader overflow
        sem_wait(&resource.reader_overflow);  
            // 2. Wait for read lock
            sem_wait(&resource.read_lock); 
                // 3. Get reader mutex to update reader count
                sem_wait(&resource.mutex_reader); 
                    // 4. If first reader, wait for write lock
                    resource.reader_count++; 
                    if (resource.reader_count == 1)
                    {
                        sem_wait(&resource.write_lock); 
                    }
                    // 5. Release mutex
                    sem_post(&resource.mutex_reader); 
            // 6. Release read lock
            sem_post(&resource.read_lock); 
        // 7. Release reader overflow
        sem_post(&resource.reader_overflow); 
        // 8. Read the data
        data = read_file();
        // 9. Get reader mutex to update reader count
        sem_wait(&resource.mutex_reader); 
            // 10. If last reader, release write lock
            resource.reader_count --;
            if (resource.reader_count == 0)
            {
                sem_post(&resource.write_lock); 
            }
        // 11. Release mutex
        sem_post(&resource.mutex_reader); 
        
        printf("Reader %d read value: %d\n", id, data);
        usleep(rand() % 1000000); // Random sleep between 0-1 second
    }
    
    return NULL;
}

// Writer function
void* writer(void* arg) {
    int id = *(int*)arg;
    
    while (1) {
        int value = rand() % 100 + 1;
        
        // TODO: Implement the write operation
        // Hint: Use semaphores to ensure proper synchronization
        // 1. Wait for writer mutex
        sem_wait(&resource.mutex_writer);
            // 2. Update writer count 
            resource.writer_count++; 
            // 3. If first writer, wait for reader lock
            if (resource.writer_count == 1)
            {
                sem_wait(&resource.read_lock);
            }

        // 4. Release writer mutex
        sem_post(&resource.mutex_writer);
        // 5. Wait for write lock
        sem_wait(&resource.write_lock); 
            // 6. Write the data
            write_file(value);
        // 7. Release write lock
        sem_post(&resource.write_lock);
        // 8. Wait for writer mutex and update writer count
        sem_wait(&resource.mutex_writer);
        resource.writer_count--;
            // 9. If the last writer, release read lock
            if (resource.writer_count == 0)
            {   
                sem_post(&resource.read_lock);
            }  
        // 10. Release writer mutex
        sem_post(&resource.mutex_writer);
        
        usleep(rand() % 1000000); // Random sleep between 0-1 second
    }
    
    return NULL;
}

int main() {
    pthread_t readers[NUM_READERS];
    pthread_t writers[NUM_WRITERS];
    int reader_ids[NUM_READERS];
    int writer_ids[NUM_WRITERS];
    
    // Initialize random seed
    srand(time(NULL));
    
    // Initialize shared resource
    resource.data = -1;
    resource.reader_count = 0;
    
    // Initialize semaphores
    sem_init(&resource.mutex_writer, 0, 1);
    sem_init(&resource.mutex_reader, 0, 1);
    sem_init(&resource.write_lock, 0, 1);
    sem_init(&resource.read_lock, 0, 1);
    sem_init(&resource.reader_overflow, 0, 1);
    
    // Create writer threads
    for (int i = 0; i < NUM_WRITERS; i++) {
        writer_ids[i] = i;
        pthread_create(&writers[i], NULL, writer, &writer_ids[i]);
    }

    // Create reader threads
    for (int i = 0; i < NUM_READERS; i++) {
        reader_ids[i] = i;
        pthread_create(&readers[i], NULL, reader, &reader_ids[i]);
    }
    
    // Wait for threads to finish
    for (int i = 0; i < NUM_WRITERS; i++) {
        pthread_join(writers[i], NULL);
    }
    for (int i = 0; i < NUM_READERS; i++) {
        pthread_join(readers[i], NULL);
    }
    
    // Clean up semaphores
    sem_destroy(&resource.mutex_writer);
    sem_destroy(&resource.mutex_reader);
    sem_destroy(&resource.write_lock);
    sem_destroy(&resource.read_lock);
    
    return 0;
} 