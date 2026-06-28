#include "vcat/device.h"

#include <stddef.h>
#include <string.h>

static const struct vcat_device_profile k_profiles[] = {
  {
    .name = "tm3",
    .sii_prefix = {
      0x08u, 0x0eu, 0x00u, 0x05u,
      0x64u, 0x00u, 0x00u, 0x00u,
      0x00u, 0x00u, 0x00u, 0x00u,
      0x00u, 0x00u, 0x61u, 0x00u,
    },
    .vendor_id = 0x0800005au,
    .product_code = 0x00016440u,
    .revision = 0x0001001au,
    .serial_base = 0x10000000u,
    .processing_time_ns = 1250u,
  },
  {
    .name = "lxm",
    .sii_prefix = {
      0x80u, 0x0cu, 0x84u, 0xeeu,
      0x00u, 0x0au, 0x00u, 0x00u,
      0x88u, 0x00u, 0x00u, 0x00u,
      0x00u, 0x00u, 0x89u, 0x00u,
    },
    .vendor_id = 0x0800005au,
    .product_code = 0x00000600u,
    .revision = 0x00000001u,
    .serial_base = 0x20000000u,
    .processing_time_ns = 1500u,
  },
};

const struct vcat_device_profile *vcat_device_profile_default(void)
{
  return &k_profiles[0];
}

const struct vcat_device_profile *vcat_device_profile_by_name(const char *name)
{
  if (name == NULL || *name == '\0') {
    return vcat_device_profile_default();
  }
  for (size_t i = 0; i < sizeof(k_profiles) / sizeof(k_profiles[0]); i++) {
    if (strcmp(name, k_profiles[i].name) == 0) {
      return &k_profiles[i];
    }
  }
  return NULL;
}
