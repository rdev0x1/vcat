#include "vcat/log.h"

#include <stdarg.h>
#include <stdio.h>
#include <time.h>

void vcat_log(const char *level, const char *fmt, ...)
{
  struct timespec ts;
  (void)clock_gettime(CLOCK_REALTIME, &ts);

  fprintf(stderr, "%lld.%03ld %-5s ",
          (long long)ts.tv_sec,
          ts.tv_nsec / 1000000L,
          level);

  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
}
