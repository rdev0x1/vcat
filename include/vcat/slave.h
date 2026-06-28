#ifndef VCAT_SLAVE_H
#define VCAT_SLAVE_H

#include <stddef.h>
#include <stdint.h>

struct vcat_datagram;
struct vcat_device_profile;

struct vcat_slave {
  uint16_t station_address;
  const struct vcat_device_profile *profile;
  uint32_t processing_time_ns;
  uint16_t al_status;
  uint16_t eeprom_word_address;
  uint8_t eeprom_busy_reads;
  uint32_t logical_output_address;
  size_t logical_output_len;
  uint32_t logical_input_address;
  size_t logical_input_len;
  uint32_t logical_diag_address;
  size_t logical_diag_len;
  uint8_t *pdo;
  size_t pdo_len;
  uint8_t *eeprom;
  size_t eeprom_len;
};

int vcat_slave_init(struct vcat_slave *slave,
                    uint16_t station_address,
                    size_t pdo_len,
                    size_t eeprom_len,
                    const struct vcat_device_profile *profile,
                    uint32_t processing_time_ns);
void vcat_slave_destroy(struct vcat_slave *slave);
uint16_t vcat_slave_apply_datagram(struct vcat_slave *slave, const struct vcat_datagram *dg);

#endif
