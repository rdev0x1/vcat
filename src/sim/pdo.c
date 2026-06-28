#include "sim_internal.h"

#include <stddef.h>
#include <stdint.h>

void vcat_pdo_seed(uint8_t *pdo, size_t len, uint8_t seed)
{
  for (size_t i = 0; i < len; i++) {
    pdo[i] = (uint8_t)(seed + i);
  }
}
