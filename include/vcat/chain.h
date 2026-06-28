#ifndef VCAT_CHAIN_H
#define VCAT_CHAIN_H

#include <stddef.h>
#include <stdint.h>

#include "vcat/device.h"
#include "vcat/frame.h"
#include "vcat/slave.h"

struct vcat_chain_config {
  size_t slave_count;
  uint16_t station_base;
  const struct vcat_device_profile *device_profile;
  uint32_t processing_time_ns;
  size_t pdo_bytes;
  size_t eeprom_bytes;
  uint32_t logical_output_base;
  size_t logical_output_bytes;
  size_t logical_output_slaves;
  uint32_t logical_input_base;
  size_t logical_input_bytes;
  size_t logical_input_slaves;
  uint32_t logical_diag_base;
  size_t logical_diag_bytes;
  size_t logical_diag_slaves;
};

struct vcat_chain {
  struct vcat_slave *slaves;
  size_t slave_count;
  uint64_t processing_time_ns;
};

int vcat_chain_init(struct vcat_chain *chain, const struct vcat_chain_config *cfg);
void vcat_chain_destroy(struct vcat_chain *chain);
void vcat_chain_process_frame(struct vcat_chain *chain, struct vcat_frame *frame);
uint64_t vcat_chain_processing_time_ns(const struct vcat_chain *chain);

#endif
