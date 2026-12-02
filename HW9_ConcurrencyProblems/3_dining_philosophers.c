/*
 * Dining Philosophers Problem with Pthreads
 * ---------------------------------------
 *
 * In this assignment, you will implement a solution to the Dining Philosophers problem
 * using Pthreads. This is a classic synchronization problem that demonstrates the
 * challenges of resource allocation and deadlock prevention.
 *
 * Problem Description:
 * - Five philosophers sit around a circular table
 * - Each philosopher needs two forks to eat
 * - Philosophers alternate between thinking and eating
 * - A philosopher must pick up both forks to eat
 * - A philosopher must put down both forks after eating
 *
 * Your Task:
 * 1. Implement the missing code in the philosopher function
 * 2. Use semaphores to ensure proper synchronization
 * 3. Implement a solution that prevents deadlock
 * 4. Ensure no philosopher starves
 *
 * Requirements:
 * - Use semaphores for synchronization
 * - Implement proper error handling
 * - Make sure the fork access is thread-safe
 * - The program should run indefinitely until interrupted
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_PHILOSOPHERS 5
#define MIN(a,b) (((a)<(b))?(a):(b))
#define MAX(a,b) (((a)>(b))?(a):(b))

// Fork structure
typedef struct {
    sem_t lock;
} Fork;

// Philosopher structure
typedef struct {
    int id;
} Philosopher;

Fork forks[NUM_PHILOSOPHERS];

// Philosopher function
void* philosopher(void* arg) {
    Philosopher* phil = (Philosopher*)arg;
    
int left = phil->id;
int right = (phil->id + 1) % NUM_PHILOSOPHERS;
int first = MIN(left, right);
int second = MAX(left, right);

    while (1) {
        // Think
        printf("Philosopher %d is thinking\n", phil->id);
        usleep(rand() % 1000000); // Random sleep between 0-1 second
        
        // TODO: Implement the eating process
        // Hint: Use resource ordering with the forks to ensure philosophers get forks in ascending order
        // 1. Pick up left fork
        sem_wait(&forks[first].lock);
        usleep(1000000);
        // This is simulating a long time waiting between fork left and right, no deadlock should happen if the solution is correct.
        usleep(1000000);
        // 2. Pick up right fork
        sem_wait(&forks[second].lock);
        // 3. Eat (sleep between 0-1 second)
        printf("Philosopher %d is eating\n", phil->id);
        usleep(rand() % 1000000);

        // 4. Put down right fork
        sem_post(&forks[second].lock);

        // 5. Put down left fork
        sem_post(&forks[first].lock);
        
        printf("Philosopher %d is eating\n", phil->id);
        usleep(rand() % 1000000); // Random sleep between 0-1 second
    }
    
    return NULL;
}

int main() {
    pthread_t philosophers[NUM_PHILOSOPHERS];
    Philosopher phil_data[NUM_PHILOSOPHERS];
    
    // Initialize random seed
    srand(time(NULL));
    
    // Initialize forks
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        sem_init(&forks[i].lock, 0, 1);
    }
    
    // Create philosopher threads
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        phil_data[i].id = i;
        pthread_create(&philosophers[i], NULL, philosopher, &phil_data[i]);
    }
    
    // Wait for threads to finish
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_join(philosophers[i], NULL);
    }
    
    // Clean up semaphores
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        sem_destroy(&forks[i].lock);
    }
    
    return 0;
} 