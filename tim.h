#ifndef TIM_H
#define TIM_H

typedef struct {
  long long tv_sec;
  long long tv_usec;
} tim_t;

void tim_reset(tim_t * t);
[[nodiscard]] float tim_delta(tim_t * t);

#ifdef TIM_IMPLEMENTATION

#ifdef _WIN32
#  define WIN32_MEAN_AND_LEAN
#  include <assert.h>
#  include <windows.h>
#else
#  include <sys/time.h>
#endif

void tim_reset(tim_t * t) {
#ifdef _WIN32
  SYSTEMTIME st; GetSystemTime(&st);

  // Contains a 64-bit value representing the number of 100-nanosecond
  // intervals since January 1, 1601 (UTC).
  FILETIME ft; assert(SystemTimeToFileTime(&st, &ft));

  ULARGE_INTEGER i;
  i.u.LowPart  = ft.dwLowDateTime;
  i.u.HighPart = ft.dwHighDateTime;

  ULONGLONG usec = i.QuadPart / 10;
  t->tv_sec  = usec / (1000*1000);
  t->tv_usec = usec % (1000*1000);
#else
  struct timeval tv;
  gettimeofday(&tv, NULL);
  t->tv_sec  = tv.tv_sec;
  t->tv_usec = tv.tv_usec;
#endif
}

float tim_delta(tim_t * t) {
  if (t->tv_sec == 0) {
    tim_reset(t);
    return 0.0;
  }

  tim_t now;
  tim_reset(&now);
  float secs  = (now.tv_sec  - t->tv_sec );
  float usecs = (now.tv_usec - t->tv_usec);
  return secs + usecs / 1000000.f;
}

#endif
#endif
