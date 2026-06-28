#include "vcat/frame.h"

static uint16_t load_be16(const uint8_t *p)
{
  return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int vcat_frame_parse(uint8_t *bytes, size_t len, struct vcat_frame *frame)
{
  if (len < VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN) {
    return -1;
  }
  if (load_be16(bytes + 12u) != VCAT_ETH_P_ETHERCAT) {
    return -1;
  }

  const uint16_t ecat_header = vcat_load_le16(bytes + VCAT_ETH_HEADER_LEN);
  const uint16_t ecat_type = (uint16_t)(ecat_header >> VCAT_ECAT_FRAME_TYPE_SHIFT);
  if (ecat_type != VCAT_ECAT_FRAME_TYPE_ETHERCAT) {
    return -1;
  }
  const size_t ecat_len = (size_t)(ecat_header & VCAT_ECAT_FRAME_LEN_MASK);
  const size_t ecat_start = VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN;
  const size_t ecat_end = ecat_start + ecat_len;
  if (ecat_end > len) {
    return -1;
  }

  frame->bytes = bytes;
  frame->len = ecat_end;
  frame->datagram_count = 0;

  size_t off = ecat_start;
  while (off < ecat_end && frame->datagram_count < VCAT_MAX_DATAGRAMS) {
    struct vcat_datagram *dg = &frame->datagrams[frame->datagram_count];
    if (vcat_datagram_parse(bytes, ecat_end, &off, dg) != 0) {
      return -1;
    }
    frame->datagram_count++;
    if (!dg->has_next) {
      break;
    }
  }

  return frame->datagram_count > 0u ? 0 : -1;
}
