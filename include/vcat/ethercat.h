#ifndef VCAT_ETHERCAT_H
#define VCAT_ETHERCAT_H

#include <stddef.h>
#include <stdint.h>

#define VCAT_ETH_P_ETHERCAT 0x88a4u
#define VCAT_ETH_HEADER_LEN 14u
#define VCAT_ECAT_HEADER_LEN 2u
#define VCAT_ECAT_DATAGRAM_HEADER_LEN 10u
#define VCAT_ECAT_WKC_LEN 2u
#define VCAT_ECAT_FRAME_LEN_MASK 0x07ffu
#define VCAT_ECAT_FRAME_TYPE_SHIFT 12u
#define VCAT_ECAT_FRAME_TYPE_ETHERCAT 0x01u
#define VCAT_ECAT_DG_LEN_MASK 0x07ffu
#define VCAT_ECAT_DG_NEXT_FLAG 0x8000u
#define VCAT_MAX_FRAME_SIZE 2048u
#define VCAT_MAX_DATAGRAMS 64u

enum vcat_ecat_cmd {
  VCAT_ECAT_CMD_NOP = 0x00,
  VCAT_ECAT_CMD_APRD = 0x01,
  VCAT_ECAT_CMD_APWR = 0x02,
  VCAT_ECAT_CMD_APRW = 0x03,
  VCAT_ECAT_CMD_FPRD = 0x04,
  VCAT_ECAT_CMD_FPWR = 0x05,
  VCAT_ECAT_CMD_FPRW = 0x06,
  VCAT_ECAT_CMD_BRD = 0x07,
  VCAT_ECAT_CMD_BWR = 0x08,
  VCAT_ECAT_CMD_BRW = 0x09,
  VCAT_ECAT_CMD_LRD = 0x0a,
  VCAT_ECAT_CMD_LWR = 0x0b,
  VCAT_ECAT_CMD_LRW = 0x0c,
  VCAT_ECAT_CMD_ARMW = 0x0d,
  VCAT_ECAT_CMD_FRMW = 0x0e,
};

static inline uint16_t vcat_load_le16(const void *p)
{
  const uint8_t *b = (const uint8_t *)p;
  return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

static inline uint32_t vcat_load_le32(const void *p)
{
  const uint8_t *b = (const uint8_t *)p;
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) |
         ((uint32_t)b[3] << 24);
}

static inline void vcat_store_le16(void *p, uint16_t v)
{
  uint8_t *b = (uint8_t *)p;
  b[0] = (uint8_t)(v & 0xffu);
  b[1] = (uint8_t)(v >> 8);
}

static inline void vcat_store_le32(void *p, uint32_t v)
{
  uint8_t *b = (uint8_t *)p;
  b[0] = (uint8_t)(v & 0xffu);
  b[1] = (uint8_t)((v >> 8) & 0xffu);
  b[2] = (uint8_t)((v >> 16) & 0xffu);
  b[3] = (uint8_t)(v >> 24);
}

static inline uint16_t vcat_ecat_frame_header(uint16_t payload_len)
{
  return (uint16_t)((payload_len & VCAT_ECAT_FRAME_LEN_MASK) |
                    (VCAT_ECAT_FRAME_TYPE_ETHERCAT << VCAT_ECAT_FRAME_TYPE_SHIFT));
}

#endif
