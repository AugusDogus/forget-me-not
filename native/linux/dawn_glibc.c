// Dawn was built against newer glibc headers. These local definitions follow
// Jibolba's older_glibc.c and stay hidden from the system graphics driver.
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

// Dawn parses decimal and hexadecimal numbers, so it does not need the C23
// binary prefix extension.
long __isoc23_strtol(const char* s, char** end, int base) { return strtol(s, end, base); }
long long __isoc23_strtoll(const char* s, char** end, int base) { return strtoll(s, end, base); }
unsigned long __isoc23_strtoul(const char* s, char** end, int base) { return strtoul(s, end, base); }
unsigned long long __isoc23_strtoull(const char* s, char** end, int base) { return strtoull(s, end, base); }

// Always use atomic reference counts, including before the first worker starts.
char __libc_single_threaded = 0;

// Dawn's std::condition_variable uses the default realtime clock. Translate a
// steady-clock deadline the same way older libstdc++ versions did.
int pthread_cond_clockwait(pthread_cond_t* condition, pthread_mutex_t* mutex,
                           clockid_t clock, const struct timespec* until) {
    if (clock == CLOCK_REALTIME) return pthread_cond_timedwait(condition, mutex, until);
    if (clock != CLOCK_MONOTONIC || until->tv_nsec < 0 || until->tv_nsec >= 1000000000) return EINVAL;
    struct timespec now, deadline;
    if (clock_gettime(clock, &now) || clock_gettime(CLOCK_REALTIME, &deadline)) return errno;
    deadline.tv_sec += until->tv_sec - now.tv_sec;
    deadline.tv_nsec += until->tv_nsec - now.tv_nsec;
    if (deadline.tv_nsec < 0) {
        deadline.tv_nsec += 1000000000;
        --deadline.tv_sec;
    } else if (deadline.tv_nsec >= 1000000000) {
        deadline.tv_nsec -= 1000000000;
        ++deadline.tv_sec;
    }
    return pthread_cond_timedwait(condition, mutex, &deadline);
}
