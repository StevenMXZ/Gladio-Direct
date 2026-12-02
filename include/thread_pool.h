#ifndef WINLATOR_THREAD_POOL_H
#define WINLATOR_THREAD_POOL_H
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
typedef struct ThreadPool_Task {
    void (*func)(void*);
    void* param;
    struct ThreadPool_Task* next;
} ThreadPool_Task;
typedef struct ThreadPool {
    uint8_t numThreads;
    unsigned working;
    bool running;
    pthread_mutex_t mutex;
    pthread_cond_t work, idle;
    pthread_t threads[8];
    ThreadPool_Task *firstTask, *lastTask;
} ThreadPool;
static inline void* threadPoolWorker(void* param) {
    ThreadPool* p = param;
    pthread_mutex_lock(&p->mutex);
    for (;;) {
        while (!p->firstTask && p->running)
            pthread_cond_wait(&p->work, &p->mutex);
        if (!p->firstTask && !p->running)
            break;
        ThreadPool_Task* t = p->firstTask;
        p->firstTask = t->next;
        if (!p->firstTask)
            p->lastTask = NULL;
        ++p->working;
        pthread_mutex_unlock(&p->mutex);
        t->func(t->param);
        free(t);
        pthread_mutex_lock(&p->mutex);
        --p->working;
        if (!p->working && !p->firstTask)
            pthread_cond_broadcast(&p->idle);
    }
    pthread_mutex_unlock(&p->mutex);
    return NULL;
}
static inline ThreadPool* ThreadPool_init(int n) {
    ThreadPool* p = calloc(1, sizeof(*p));
    if (!p)
        return NULL;
    pthread_mutex_init(&p->mutex, NULL);
    pthread_cond_init(&p->work, NULL);
    pthread_cond_init(&p->idle, NULL);
    p->running = true;
    if (n > 8)
        n = 8;
    for (int i = 0; i < n; i++) {
        if (!pthread_create(&p->threads[p->numThreads], NULL, threadPoolWorker, p))
            ++p->numThreads;
    }
    if (!p->numThreads) {
        pthread_cond_destroy(&p->idle);
        pthread_cond_destroy(&p->work);
        pthread_mutex_destroy(&p->mutex);
        free(p);
        return NULL;
    }
    return p;
}
static inline void ThreadPool_run(ThreadPool* p, void (*func)(void*), void* param) {
    ThreadPool_Task* t = malloc(sizeof(*t));
    if (!p || !t) {
        free(t);
        func(param);
        return;
    }
    *t = (ThreadPool_Task){func, param, NULL};
    pthread_mutex_lock(&p->mutex);
    if (p->lastTask)
        p->lastTask->next = t;
    else
        p->firstTask = t;
    p->lastTask = t;
    pthread_cond_signal(&p->work);
    pthread_mutex_unlock(&p->mutex);
}
static inline void ThreadPool_wait(ThreadPool* p) {
    if (!p)
        return;
    pthread_mutex_lock(&p->mutex);
    while (p->firstTask || p->working)
        pthread_cond_wait(&p->idle, &p->mutex);
    pthread_mutex_unlock(&p->mutex);
}
static inline void ThreadPool_destroy(ThreadPool* p) {
    if (!p)
        return;
    pthread_mutex_lock(&p->mutex);
    p->running = false;
    pthread_cond_broadcast(&p->work);
    pthread_mutex_unlock(&p->mutex);
    for (unsigned i = 0; i < p->numThreads; i++)
        pthread_join(p->threads[i], NULL);
    pthread_cond_destroy(&p->idle);
    pthread_cond_destroy(&p->work);
    pthread_mutex_destroy(&p->mutex);
    free(p);
}
#endif
