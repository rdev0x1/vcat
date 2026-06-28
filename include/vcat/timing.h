#ifndef VCAT_TIMING_H
#define VCAT_TIMING_H

#include <stdbool.h>
#include <stdint.h>

struct vcat_runtime_config {
  int cpu;
  int fifo_priority;
  bool lock_memory;
};

int vcat_runtime_apply(const struct vcat_runtime_config *cfg);
uint64_t vcat_clock_monotonic_ns(void);
uint64_t vcat_latency_elapsed_ns(uint64_t start_ns);

#endif
