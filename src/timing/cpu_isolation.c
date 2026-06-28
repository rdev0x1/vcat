#include "vcat/timing.h"

#include <errno.h>
#include <sched.h>
#include <string.h>
#include <sys/mman.h>

static int apply_cpu(int cpu)
{
  if (cpu < 0) {
    return 0;
  }
  cpu_set_t set;
  CPU_ZERO(&set);
  CPU_SET((size_t)cpu, &set);
  return sched_setaffinity(0, sizeof(set), &set);
}

static int apply_fifo(int priority)
{
  if (priority <= 0) {
    return 0;
  }
  struct sched_param param;
  memset(&param, 0, sizeof(param));
  param.sched_priority = priority;
  return sched_setscheduler(0, SCHED_FIFO, &param);
}

int vcat_runtime_apply(const struct vcat_runtime_config *cfg)
{
  int rc = 0;
  if (cfg->lock_memory && mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
    rc = -1;
  }
  if (apply_cpu(cfg->cpu) != 0) {
    rc = -1;
  }
  if (apply_fifo(cfg->fifo_priority) != 0) {
    rc = -1;
  }
  if (rc != 0 && errno == 0) {
    errno = EPERM;
  }
  return rc;
}
