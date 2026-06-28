#include "vcat/timing.h"

#include <stdint.h>

uint64_t vcat_latency_elapsed_ns(uint64_t start_ns)
{
  const uint64_t now = vcat_clock_monotonic_ns();
  return now >= start_ns ? now - start_ns : 0u;
}
