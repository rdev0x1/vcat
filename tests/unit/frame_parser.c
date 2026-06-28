#include "vcat/ethercat.h"
#include "vcat/frame.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void store_be16(uint8_t *p, uint16_t v)
{
  p[0] = (uint8_t)(v >> 8);
  p[1] = (uint8_t)(v & 0xffu);
}

static size_t append_datagram(uint8_t *buf,
                              size_t off,
                              uint8_t cmd,
                              uint8_t idx,
                              uint32_t address,
                              uint16_t data_len,
                              bool more,
                              uint16_t wkc)
{
  buf[off] = cmd;
  buf[off + 1u] = idx;
  vcat_store_le32(buf + off + 2u, address);
  vcat_store_le16(buf + off + 6u, (uint16_t)(data_len | (more ? VCAT_ECAT_DG_NEXT_FLAG : 0u)));
  vcat_store_le16(buf + off + 8u, 0u);
  memset(buf + off + VCAT_ECAT_DATAGRAM_HEADER_LEN, 0xa5, data_len);
  vcat_store_le16(buf + off + VCAT_ECAT_DATAGRAM_HEADER_LEN + data_len, wkc);
  return off + VCAT_ECAT_DATAGRAM_HEADER_LEN + data_len + VCAT_ECAT_WKC_LEN;
}

static size_t make_frame(uint8_t *buf, size_t cap, uint16_t ethertype, uint16_t ecat_header)
{
  const uint16_t payload_len =
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 4u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN);
  if (cap < VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN + payload_len) {
    return 0;
  }

  memset(buf, 0, cap);
  store_be16(buf + 12u, ethertype);
  vcat_store_le16(buf + VCAT_ETH_HEADER_LEN, ecat_header);

  size_t off = VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN;
  off = append_datagram(buf, off, VCAT_ECAT_CMD_LWR, 0x10u, 0x01000000u, 4u, true, 3u);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_FPRD, 0x11u, 0x013003e9u, 2u, false, 1u);
  return off;
}

static int expect_parse_ok(void)
{
  uint8_t bytes[128];
  const uint16_t payload_len =
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 4u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN);
  const size_t len = make_frame(bytes, sizeof(bytes), VCAT_ETH_P_ETHERCAT, vcat_ecat_frame_header(payload_len));

  struct vcat_frame frame;
  if (vcat_frame_parse(bytes, len, &frame) != 0) {
    return 1;
  }
  if (frame.len != len) {
    return 5;
  }
  if (frame.datagram_count != 2u) {
    return 2;
  }
  if (frame.datagrams[0].cmd != VCAT_ECAT_CMD_LWR ||
      frame.datagrams[0].idx != 0x10u ||
      frame.datagrams[0].address != 0x01000000u ||
      frame.datagrams[0].length != 4u ||
      vcat_load_le16(frame.datagrams[0].wkc) != 3u ||
      !frame.datagrams[0].has_next) {
    return 3;
  }
  if (frame.datagrams[1].cmd != VCAT_ECAT_CMD_FPRD ||
      frame.datagrams[1].adp != 1001u ||
      frame.datagrams[1].ado != 0x0130u ||
      frame.datagrams[1].length != 2u ||
      vcat_load_le16(frame.datagrams[1].wkc) != 1u ||
      frame.datagrams[1].has_next) {
    return 4;
  }

  bytes[len] = 0xdeu;
  bytes[len + 1u] = 0xadu;
  if (vcat_frame_parse(bytes, len + 2u, &frame) != 0 || frame.len != len) {
    return 6;
  }
  return 0;
}

static int expect_rejects(void)
{
  uint8_t bytes[128];
  const uint16_t payload_len =
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 4u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN);
  size_t len = make_frame(bytes, sizeof(bytes), 0x0800u, vcat_ecat_frame_header(payload_len));
  struct vcat_frame frame;
  if (vcat_frame_parse(bytes, len, &frame) == 0) {
    return 10;
  }

  len = make_frame(bytes, sizeof(bytes), VCAT_ETH_P_ETHERCAT, payload_len);
  if (vcat_frame_parse(bytes, len, &frame) == 0) {
    return 11;
  }

  len = make_frame(bytes, sizeof(bytes), VCAT_ETH_P_ETHERCAT, vcat_ecat_frame_header(payload_len));
  if (vcat_frame_parse(bytes, len - 1u, &frame) == 0) {
    return 12;
  }

  vcat_store_le16(bytes + VCAT_ETH_HEADER_LEN, vcat_ecat_frame_header((uint16_t)(payload_len + 1u)));
  if (vcat_frame_parse(bytes, len, &frame) == 0) {
    return 13;
  }
  return 0;
}

int main(void)
{
  int rc = expect_parse_ok();
  if (rc != 0) {
    return rc;
  }
  rc = expect_rejects();
  if (rc != 0) {
    return rc;
  }
  puts("ok");
  return 0;
}
