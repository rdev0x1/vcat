#include "sim_internal.h"

#include "vcat/device.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void store_le32(uint8_t *p, uint32_t v)
{
  p[0] = (uint8_t)(v & 0xffu);
  p[1] = (uint8_t)((v >> 8) & 0xffu);
  p[2] = (uint8_t)((v >> 16) & 0xffu);
  p[3] = (uint8_t)(v >> 24);
}

void vcat_eeprom_seed(uint8_t *eeprom,
                      size_t len,
                      uint16_t station_address,
                      const struct vcat_device_profile *profile)
{
  if (len < 32u) {
    return;
  }

  if (profile == NULL) {
    profile = vcat_device_profile_default();
  }
  memcpy(eeprom, profile->sii_prefix, sizeof(profile->sii_prefix));

  store_le32(eeprom + 0x10u, profile->vendor_id);
  store_le32(eeprom + 0x14u, profile->product_code);
  store_le32(eeprom + 0x18u, profile->revision);
  store_le32(eeprom + 0x1cu, profile->serial_base | station_address);
}
