#include "call_watch.h"
#include "render_profile.h"
#include <pthread.h>
#include <stdio.h>
#include "winlator.h"

/* Only startup profiling takes this lock. Slots are released at outermost return,
 * so sequential short-lived application threads do not exhaust the registry. */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static pthread_t worker;
static bool running, stopping;
static _Thread_local int threadSlot = -1;
static struct {
    const char* operation;
    uint64_t start, report;
    pid_t tid;
} slots[128];

static void* watch_calls(void* unused) {
    (void)unused;
    pthread_mutex_lock(&lock);
    while (!stopping) {
        bool active = false;
        for (unsigned i = 0; i < ARRAY_SIZE(slots); ++i) active |= slots[i].operation != NULL;
        if (!active) { pthread_cond_wait(&wake, &lock); continue; }
        struct timespec deadline;
        clock_gettime(CLOCK_REALTIME, &deadline);
        deadline.tv_sec++;
        pthread_cond_timedwait(&wake, &lock, &deadline);
        if (stopping) break;
        uint64_t now = gd_profile_now();
        for (unsigned i = 0; i < ARRAY_SIZE(slots); ++i) {
            if (!slots[i].operation || now - slots[i].start < 2000000000ull ||
                (slots[i].report && now - slots[i].report < 5000000000ull)) continue;
            println("GladioCallWait tid=%d operation=%s elapsed_ms=%.1f",
                slots[i].tid, slots[i].operation, (now - slots[i].start) / 1e6);
            slots[i].report = now;
        }
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}
GDCallWatch gd_call_watch_begin(const char* operation, bool enabled) {
    GDCallWatch scope = {.slot = -1};
    if (!enabled) return scope;
    pthread_mutex_lock(&lock);
    if (!running) {
        stopping = false;
        if (pthread_create(&worker, NULL, watch_calls, NULL)) {
            pthread_mutex_unlock(&lock);
            return scope;
        }
        running = true;
    }
    int index = threadSlot;
    if (index < 0) {
        for (unsigned i = 0; i < ARRAY_SIZE(slots); ++i) {
            if (!slots[i].operation) { index = (int)i; break; }
        }
    }
    if (index >= 0) {
        threadSlot = index;
        scope.slot = index;
        scope.previous = slots[index].operation;
        scope.previousStart = slots[index].start;
        scope.previousReport = slots[index].report;
        slots[index].operation = operation;
        slots[index].start = gd_profile_now();
        slots[index].report = 0;
        slots[index].tid = currentThreadId();
        if (!scope.previous) pthread_cond_signal(&wake);
    }
    pthread_mutex_unlock(&lock);
    return scope;
}
void gd_call_watch_end(GDCallWatch* scope) {
    if (scope->slot < 0) return;
    pthread_mutex_lock(&lock);
    slots[scope->slot].operation = scope->previous;
    slots[scope->slot].start = scope->previousStart;
    slots[scope->slot].report = scope->previousReport;
    if (!scope->previous) threadSlot = -1;
    pthread_mutex_unlock(&lock);
}
/* Stop before unloading the DSO; no worker may retain its code or strings. */
void gd_call_watch_stop(void) {
    pthread_mutex_lock(&lock);
    bool join = running;
    stopping = true;
    pthread_cond_signal(&wake);
    pthread_mutex_unlock(&lock);
    if (join) pthread_join(worker, NULL);
    pthread_mutex_lock(&lock);
    running = false;
    pthread_mutex_unlock(&lock);
}
__attribute__((destructor)) static void unload_watch(void) {
    gd_call_watch_stop();
}
