#ifndef VCAT_FRAME_H
#define VCAT_FRAME_H

#include <stddef.h>
#include <stdint.h>

#include "vcat/datagram.h"
#include "vcat/ethercat.h"

struct vcat_frame {
  uint8_t *bytes;
  size_t len;
  struct vcat_datagram datagrams[VCAT_MAX_DATAGRAMS];
  size_t datagram_count;
};

int vcat_frame_parse(uint8_t *bytes, size_t len, struct vcat_frame *frame);

#endif
