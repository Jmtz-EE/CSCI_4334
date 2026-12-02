#ifndef SYNC_H
#define SYNC_H

#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Checked wrappers around pthread mutexes and POSIX semaphores.
// A failure here means the program is already in an undefined state (for example a
// destroyed or uninitialized object), so the wrappers report the error and abort.

static inline void sync_fail(const char* what, int err) {
    fprintf(stderr, "fatal: %s failed: %s\n", what, strerror(err));
    abort();
}

static inline void sync_mutex_init(pthread_mutex_t* mutex) {
    int err = pthread_mutex_init(mutex, NULL);
    if (err != 0) sync_fail("pthread_mutex_init", err);
}

static inline void sync_mutex_destroy(pthread_mutex_t* mutex) {
    int err = pthread_mutex_destroy(mutex);
    if (err != 0) sync_fail("pthread_mutex_destroy", err);
}

static inline void sync_lock(pthread_mutex_t* mutex) {
    int err = pthread_mutex_lock(mutex);
    if (err != 0) sync_fail("pthread_mutex_lock", err);
}

static inline void sync_unlock(pthread_mutex_t* mutex) {
    int err = pthread_mutex_unlock(mutex);
    if (err != 0) sync_fail("pthread_mutex_unlock", err);
}

static inline void sync_sem_init(sem_t* sem, unsigned int value) {
    if (sem_init(sem, 0, value) != 0) sync_fail("sem_init", errno);
}

static inline void sync_sem_destroy(sem_t* sem) {
    if (sem_destroy(sem) != 0) sync_fail("sem_destroy", errno);
}

static inline void sync_wait(sem_t* sem) {
    while (sem_wait(sem) != 0) {
        if (errno != EINTR) sync_fail("sem_wait", errno);
    }
}

static inline void sync_post(sem_t* sem) {
    if (sem_post(sem) != 0) sync_fail("sem_post", errno);
}

static inline void sync_join(pthread_t thread) {
    int err = pthread_join(thread, NULL);
    if (err != 0) sync_fail("pthread_join", err);
}

#endif // SYNC_H
