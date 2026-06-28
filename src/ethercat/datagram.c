#include "vcat/datagram.h"

#include "vcat/ethercat.h"

#include <stddef.h>

int vcat_datagram_parse(uint8_t *buf, size_t len, size_t *offset, struct vcat_datagram *dg)
{
  const size_t off = *offset;
  if (off + VCAT_ECAT_DATAGRAM_HEADER_LEN + VCAT_ECAT_WKC_LEN > len) {
    return -1;
  }

  const uint16_t len_flags = vcat_load_le16(buf + off + 6u);
  const uint16_t payload_len = (uint16_t)(len_flags & VCAT_ECAT_DG_LEN_MASK);
  const size_t data_off = off + VCAT_ECAT_DATAGRAM_HEADER_LEN;
  const size_t wkc_off = data_off + payload_len;
  if (wkc_off + VCAT_ECAT_WKC_LEN > len) {
    return -1;
  }

  dg->cmd = buf[off];
  dg->idx = buf[off + 1u];
  dg->address_bytes = buf + off + 2u;
  dg->address = vcat_load_le32(buf + off + 2u);
  dg->adp = (uint16_t)(dg->address & 0xffffu);
  dg->ado = (uint16_t)(dg->address >> 16);
  dg->length = payload_len;
  dg->irq = vcat_load_le16(buf + off + 8u);
  dg->data = buf + data_off;
  dg->wkc = buf + wkc_off;
  dg->has_next = (len_flags & VCAT_ECAT_DG_NEXT_FLAG) != 0u;

  *offset = wkc_off + VCAT_ECAT_WKC_LEN;
  return 0;
}

void vcat_datagram_add_adp(struct vcat_datagram *dg, uint16_t delta)
{
  dg->adp = (uint16_t)(dg->adp + delta);
  dg->address = ((uint32_t)dg->ado << 16) | dg->adp;
  vcat_store_le16(dg->address_bytes, dg->adp);
}

void vcat_datagram_add_wkc(struct vcat_datagram *dg, uint16_t delta)
{
  const uint16_t old = vcat_load_le16(dg->wkc);
  vcat_store_le16(dg->wkc, (uint16_t)(old + delta));
}
