#ifndef GD_CALL_WATCH_H
#define GD_CALL_WATCH_H
#include <stdbool.h>
#include <stdint.h>
typedef struct GDCallWatch {
    int slot;
    const char* previous;
    uint64_t previousStart, previousReport;
} GDCallWatch;
/* Operation names must be static strings. Diagnostics never call EGL/GLES. */
GDCallWatch gd_call_watch_begin(const char* operation, bool enabled);
void gd_call_watch_end(GDCallWatch* scope);
void gd_call_watch_stop(void);
static inline void gd_call_watch_cleanup(GDCallWatch* scope) {
    if (scope->slot >= 0) gd_call_watch_end(scope);
}
#define GD_CALL_WATCH(operation, enabled) \
    GDCallWatch gd_call_scope __attribute__((cleanup(gd_call_watch_cleanup))) = \
        ((enabled) ? gd_call_watch_begin(operation, true) : (GDCallWatch){.slot = -1})
#endif
