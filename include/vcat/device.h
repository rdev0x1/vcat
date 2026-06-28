#ifndef VCAT_DEVICE_H
#define VCAT_DEVICE_H

#include <stdint.h>

struct vcat_device_profile {
  const char *name;
  uint8_t sii_prefix[16];
  uint32_t vendor_id;
  uint32_t product_code;
  uint32_t revision;
  uint32_t serial_base;
  uint32_t processing_time_ns;
};

const struct vcat_device_profile *vcat_device_profile_default(void);
const struct vcat_device_profile *vcat_device_profile_by_name(const char *name);

#endif
