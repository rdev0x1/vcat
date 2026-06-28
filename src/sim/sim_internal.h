#ifndef VCAT_SIM_INTERNAL_H
#define VCAT_SIM_INTERNAL_H

#include <stddef.h>
#include <stdint.h>

struct vcat_device_profile;

void vcat_pdo_seed(uint8_t *pdo, size_t len, uint8_t seed);
void vcat_eeprom_seed(uint8_t *eeprom,
                      size_t len,
                      uint16_t station_address,
                      const struct vcat_device_profile *profile);

#endif
