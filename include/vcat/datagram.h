#ifndef VCAT_DATAGRAM_H
#define VCAT_DATAGRAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct vcat_datagram {
  uint8_t cmd;
  uint8_t idx;
  uint32_t address;
  uint16_t adp;
  uint16_t ado;
  uint16_t length;
  uint16_t irq;
  uint8_t *address_bytes;
  uint8_t *data;
  uint8_t *wkc;
  bool has_next;
};

const char *vcat_ecat_cmd_name(uint8_t cmd);
int vcat_datagram_parse(uint8_t *buf, size_t len, size_t *offset, struct vcat_datagram *dg);
void vcat_datagram_add_adp(struct vcat_datagram *dg, uint16_t delta);
void vcat_datagram_add_wkc(struct vcat_datagram *dg, uint16_t delta);

#endif
