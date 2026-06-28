#include "vcat/chain.h"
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

static size_t make_fprd_frame(uint8_t *buf, size_t cap)
{
  const uint16_t payload_len = VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN;
  if (cap < VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN + payload_len) {
    return 0;
  }

  const uint8_t dst[6] = {0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u};
  const uint8_t src[6] = {0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu};
  memcpy(buf, dst, sizeof(dst));
  memcpy(buf + 6u, src, sizeof(src));
  store_be16(buf + 12u, VCAT_ETH_P_ETHERCAT);
  vcat_store_le16(buf + VCAT_ETH_HEADER_LEN, vcat_ecat_frame_header(payload_len));

  size_t off = VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN;
  buf[off] = VCAT_ECAT_CMD_FPRD;
  buf[off + 1u] = 0x42u;
  vcat_store_le16(buf + off + 2u, 1001u);
  vcat_store_le16(buf + off + 4u, 0x0130u);
  vcat_store_le16(buf + off + 6u, 2u);
  vcat_store_le16(buf + off + 8u, 0u);
  memset(buf + off + VCAT_ECAT_DATAGRAM_HEADER_LEN, 0, 2u);
  vcat_store_le16(buf + off + VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u, 0u);
  return VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN + payload_len;
}

static size_t append_datagram(uint8_t *buf,
                              size_t off,
                              uint8_t cmd,
                              uint8_t idx,
                              uint16_t adp,
                              uint16_t ado,
                              uint16_t data_len,
                              bool more)
{
  buf[off] = cmd;
  buf[off + 1u] = idx;
  vcat_store_le16(buf + off + 2u, adp);
  vcat_store_le16(buf + off + 4u, ado);
  vcat_store_le16(buf + off + 6u, (uint16_t)(data_len | (more ? VCAT_ECAT_DG_NEXT_FLAG : 0u)));
  vcat_store_le16(buf + off + 8u, 0u);
  memset(buf + off + VCAT_ECAT_DATAGRAM_HEADER_LEN, 0, data_len);
  vcat_store_le16(buf + off + VCAT_ECAT_DATAGRAM_HEADER_LEN + data_len, 0u);
  return off + VCAT_ECAT_DATAGRAM_HEADER_LEN + data_len + VCAT_ECAT_WKC_LEN;
}

static size_t make_captured_cycle_frame(uint8_t *buf, size_t cap)
{
  const uint16_t payload_len =
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 8u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 38u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 40u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 8u + VCAT_ECAT_WKC_LEN) +
    (3u * (VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN)) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN);
  if (cap < VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN + payload_len) {
    return 0;
  }

  memset(buf, 0, cap);
  store_be16(buf + 12u, VCAT_ETH_P_ETHERCAT);
  vcat_store_le16(buf + VCAT_ETH_HEADER_LEN, vcat_ecat_frame_header(payload_len));

  size_t off = VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN;
  off = append_datagram(buf, off, VCAT_ECAT_CMD_ARMW, 1u, 0u, 0x0910u, 8u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_LWR, 196u, 0x0000u, 0x0100u, 38u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_LRD, 192u, 0x0000u, 0x0200u, 40u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_LRD, 138u, 0x0000u, 0x0008u, 8u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_FPRD, 137u, 1007u, 0x080cu, 2u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_FPRD, 129u, 1009u, 0x0130u, 2u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_FPRD, 144u, 1009u, 0x0110u, 2u, true);
  off = append_datagram(buf, off, VCAT_ECAT_CMD_BRD, 173u, 0u, 0x0130u, 2u, false);
  return off;
}

static int test_captured_frame_layout(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 1,
    .station_base = 1001,
    .pdo_bytes = 32,
    .eeprom_bytes = 256,
  };
  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg) != 0) {
    return 10;
  }

  uint8_t bytes[128];
  const size_t len = make_fprd_frame(bytes, sizeof(bytes));
  struct vcat_frame frame;
  if (vcat_frame_parse(bytes, len, &frame) != 0) {
    vcat_chain_destroy(&chain);
    return 11;
  }
  if (frame.datagram_count != 1u ||
      frame.datagrams[0].cmd != VCAT_ECAT_CMD_FPRD ||
      frame.datagrams[0].adp != 1001u ||
      frame.datagrams[0].ado != 0x0130u ||
      frame.datagrams[0].length != 2u) {
    vcat_chain_destroy(&chain);
    return 12;
  }

  vcat_chain_process_frame(&chain, &frame);
  if (vcat_load_le16(frame.datagrams[0].wkc) != 1u) {
    vcat_chain_destroy(&chain);
    return 13;
  }
  if (vcat_load_le16(frame.datagrams[0].data) != 0x0008u) {
    vcat_chain_destroy(&chain);
    return 14;
  }

  if (bytes[0] != 0x01u || bytes[6] != 0x0au) {
    vcat_chain_destroy(&chain);
    return 15;
  }

  vcat_chain_destroy(&chain);
  return 0;
}

static int test_real_capture_wkc_shape(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 9,
    .station_base = 1001,
    .pdo_bytes = 32,
    .eeprom_bytes = 256,
    .logical_output_base = 0x01000000u,
    .logical_output_bytes = 38,
    .logical_output_slaves = 5,
    .logical_input_base = 0x02000000u,
    .logical_input_bytes = 40,
    .logical_input_slaves = 5,
    .logical_diag_base = 0x00080000u,
    .logical_diag_bytes = 8,
    .logical_diag_slaves = 8,
  };
  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg) != 0) {
    return 20;
  }

  uint8_t bytes[256];
  const size_t len = make_captured_cycle_frame(bytes, sizeof(bytes));
  struct vcat_frame frame;
  if (vcat_frame_parse(bytes, len, &frame) != 0 || frame.datagram_count != 8u) {
    vcat_chain_destroy(&chain);
    return 21;
  }

  vcat_chain_process_frame(&chain, &frame);
  const uint16_t expected[] = {9u, 5u, 5u, 8u, 1u, 1u, 1u, 9u};
  uint16_t total = 0;
  for (size_t i = 0; i < frame.datagram_count; i++) {
    const uint16_t wkc = vcat_load_le16(frame.datagrams[i].wkc);
    total = (uint16_t)(total + wkc);
    if (wkc != expected[i]) {
      vcat_chain_destroy(&chain);
      return 22;
    }
  }
  if (total != 39u) {
    vcat_chain_destroy(&chain);
    return 23;
  }
  if (frame.datagrams[0].adp != 9u || frame.datagrams[7].adp != 9u) {
    vcat_chain_destroy(&chain);
    return 24;
  }

  vcat_chain_destroy(&chain);
  return 0;
}

static int test_tail_chain_position_accounting(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 120,
    .station_base = 1001,
    .pdo_bytes = 32,
    .eeprom_bytes = 256,
  };
  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg) != 0) {
    return 30;
  }

  uint8_t bytes[128];
  const uint16_t payload_len =
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 2u + VCAT_ECAT_WKC_LEN) +
    (VCAT_ECAT_DATAGRAM_HEADER_LEN + 1u + VCAT_ECAT_WKC_LEN);
  memset(bytes, 0, sizeof(bytes));
  store_be16(bytes + 12u, VCAT_ETH_P_ETHERCAT);
  vcat_store_le16(bytes + VCAT_ETH_HEADER_LEN, vcat_ecat_frame_header(payload_len));

  size_t off = VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN;
  off = append_datagram(bytes, off, VCAT_ECAT_CMD_BRD, 0x10u, 9u, 0x0130u, 2u, true);
  off = append_datagram(bytes, off, VCAT_ECAT_CMD_APWR, 0x11u, 0xfff9u, 0x0500u, 1u, false);

  struct vcat_frame frame;
  if (vcat_frame_parse(bytes, off, &frame) != 0 || frame.datagram_count != 2u) {
    vcat_chain_destroy(&chain);
    return 31;
  }

  vcat_store_le16(frame.datagrams[0].wkc, 9u);
  vcat_store_le16(frame.datagrams[0].data, 0x0009u);
  vcat_chain_process_frame(&chain, &frame);

  if (frame.datagrams[0].adp != 129u ||
      vcat_load_le16(frame.datagrams[0].wkc) != 129u ||
      vcat_load_le16(frame.datagrams[0].data) != 0x0009u) {
    vcat_chain_destroy(&chain);
    return 32;
  }

  if (frame.datagrams[1].adp != 0x0071u ||
      vcat_load_le16(frame.datagrams[1].wkc) != 1u) {
    vcat_chain_destroy(&chain);
    return 33;
  }

  vcat_chain_destroy(&chain);
  return 0;
}

static int process_single_ap_datagram(struct vcat_chain *chain,
                                      uint8_t cmd,
                                      uint16_t adp,
                                      uint16_t ado,
                                      uint16_t data_len,
                                      const uint8_t *write_data,
                                      uint8_t *read_data,
                                      uint16_t *wkc,
                                      uint16_t *out_adp)
{
  uint8_t bytes[96];
  const uint16_t payload_len = VCAT_ECAT_DATAGRAM_HEADER_LEN + data_len + VCAT_ECAT_WKC_LEN;
  memset(bytes, 0, sizeof(bytes));
  store_be16(bytes + 12u, VCAT_ETH_P_ETHERCAT);
  vcat_store_le16(bytes + VCAT_ETH_HEADER_LEN, vcat_ecat_frame_header(payload_len));

  size_t off = VCAT_ETH_HEADER_LEN + VCAT_ECAT_HEADER_LEN;
  off = append_datagram(bytes, off, cmd, 0x10u, adp, ado, data_len, false);

  struct vcat_frame frame;
  if (vcat_frame_parse(bytes, off, &frame) != 0 || frame.datagram_count != 1u) {
    return -1;
  }
  if (write_data != NULL && data_len > 0u) {
    memcpy(frame.datagrams[0].data, write_data, data_len);
  }

  vcat_chain_process_frame(chain, &frame);
  if (read_data != NULL && data_len > 0u) {
    memcpy(read_data, frame.datagrams[0].data, data_len);
  }
  if (wkc != NULL) {
    *wkc = vcat_load_le16(frame.datagrams[0].wkc);
  }
  if (out_adp != NULL) {
    *out_adp = frame.datagrams[0].adp;
  }
  return 0;
}

static int test_sii_identity_reads(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 1,
    .station_base = 1010,
    .pdo_bytes = 32,
    .eeprom_bytes = 2048,
  };
  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg) != 0) {
    return 40;
  }

  uint16_t wkc = 0;
  uint16_t adp = 0;
  uint8_t addr[2] = {0x00u, 0x00u};
  uint8_t trigger[1] = {0x01u};
  uint8_t status[1] = {0u};
  uint8_t identity[4] = {0u};

  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0504u, 2u,
                                 addr, NULL, &wkc, &adp) != 0 ||
      wkc != 1u || adp != 1u) {
    vcat_chain_destroy(&chain);
    return 41;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0503u, 1u,
                                 trigger, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 42;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0503u, 1u,
                                 NULL, status, &wkc, NULL) != 0 ||
      wkc != 1u || status[0] != 0x81u) {
    vcat_chain_destroy(&chain);
    return 43;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0503u, 1u,
                                 NULL, status, &wkc, NULL) != 0 ||
      wkc != 1u || status[0] != 0x00u) {
    vcat_chain_destroy(&chain);
    return 44;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0508u, 4u,
                                 NULL, identity, &wkc, NULL) != 0 ||
      wkc != 1u ||
      identity[0] != 0x08u || identity[1] != 0x0eu ||
      identity[2] != 0x00u || identity[3] != 0x05u) {
    vcat_chain_destroy(&chain);
    return 45;
  }

  addr[0] = 0x08u;
  addr[1] = 0x00u;
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0504u, 2u,
                                 addr, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 46;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0503u, 1u,
                                 trigger, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 47;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0503u, 1u,
                                 NULL, status, &wkc, NULL) != 0 ||
      wkc != 1u || status[0] != 0x81u) {
    vcat_chain_destroy(&chain);
    return 48;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0503u, 1u,
                                 NULL, status, &wkc, NULL) != 0 ||
      wkc != 1u || status[0] != 0x00u) {
    vcat_chain_destroy(&chain);
    return 49;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0508u, 4u,
                                 NULL, identity, &wkc, NULL) != 0 ||
      wkc != 1u ||
      identity[0] != 0x5au || identity[1] != 0x00u ||
      identity[2] != 0x00u || identity[3] != 0x08u) {
    vcat_chain_destroy(&chain);
    return 50;
  }

  vcat_chain_destroy(&chain);
  return 0;
}

static int test_al_control_state_mapping(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 1,
    .station_base = 1010,
    .pdo_bytes = 32,
    .eeprom_bytes = 2048,
  };
  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg) != 0) {
    return 60;
  }

  uint16_t wkc = 0;
  uint8_t control[2] = {0x21u, 0x00u};
  uint8_t status[2] = {0u};
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0120u, 2u,
                                 control, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 61;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0130u, 2u,
                                 NULL, status, &wkc, NULL) != 0 ||
      wkc != 1u || vcat_load_le16(status) != 0x0001u) {
    vcat_chain_destroy(&chain);
    return 62;
  }

  control[0] = 0x02u;
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0120u, 2u,
                                 control, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 63;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0130u, 2u,
                                 NULL, status, &wkc, NULL) != 0 ||
      wkc != 1u || vcat_load_le16(status) != 0x0002u) {
    vcat_chain_destroy(&chain);
    return 64;
  }

  vcat_chain_destroy(&chain);
  return 0;
}

static int test_lxm_profile_identity_and_timing(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 2,
    .station_base = 1100,
    .device_profile = vcat_device_profile_by_name("lxm"),
    .processing_time_ns = 1500,
    .pdo_bytes = 32,
    .eeprom_bytes = 2048,
  };
  struct vcat_chain chain;
  if (cfg.device_profile == NULL || vcat_chain_init(&chain, &cfg) != 0) {
    return 70;
  }
  if (vcat_chain_processing_time_ns(&chain) != 3000u) {
    vcat_chain_destroy(&chain);
    return 71;
  }

  uint16_t wkc = 0;
  uint8_t addr[2] = {0x00u, 0x00u};
  uint8_t identity[4] = {0u};
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0504u, 2u,
                                 addr, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 72;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0508u, 4u,
                                 NULL, identity, &wkc, NULL) != 0 ||
      wkc != 1u ||
      identity[0] != 0x80u || identity[1] != 0x0cu ||
      identity[2] != 0x84u || identity[3] != 0xeeu) {
    vcat_chain_destroy(&chain);
    return 73;
  }

  addr[0] = 0x08u;
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0504u, 2u,
                                 addr, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 74;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0508u, 4u,
                                 NULL, identity, &wkc, NULL) != 0 ||
      wkc != 1u ||
      identity[0] != 0x5au || identity[1] != 0x00u ||
      identity[2] != 0x00u || identity[3] != 0x08u) {
    vcat_chain_destroy(&chain);
    return 75;
  }

  addr[0] = 0x0au;
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APWR, 0u, 0x0504u, 2u,
                                 addr, NULL, &wkc, NULL) != 0 || wkc != 1u) {
    vcat_chain_destroy(&chain);
    return 76;
  }
  if (process_single_ap_datagram(&chain, VCAT_ECAT_CMD_APRD, 0u, 0x0508u, 4u,
                                 NULL, identity, &wkc, NULL) != 0 ||
      wkc != 1u ||
      identity[0] != 0x00u || identity[1] != 0x06u ||
      identity[2] != 0x00u || identity[3] != 0x00u) {
    vcat_chain_destroy(&chain);
    return 77;
  }

  vcat_chain_destroy(&chain);
  return 0;
}

int main(void)
{
  struct vcat_chain_config cfg = {
    .slave_count = 2,
    .station_base = 1001,
    .pdo_bytes = 32,
    .eeprom_bytes = 256,
  };
  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg) != 0) {
    return 1;
  }
  if (chain.slave_count != 2u) {
    vcat_chain_destroy(&chain);
    return 2;
  }
  vcat_chain_destroy(&chain);

  const int layout_rc = test_captured_frame_layout();
  if (layout_rc != 0) {
    return layout_rc;
  }

  const int wkc_rc = test_real_capture_wkc_shape();
  if (wkc_rc != 0) {
    return wkc_rc;
  }

  const int tail_rc = test_tail_chain_position_accounting();
  if (tail_rc != 0) {
    return tail_rc;
  }

  const int sii_rc = test_sii_identity_reads();
  if (sii_rc != 0) {
    return sii_rc;
  }

  const int al_rc = test_al_control_state_mapping();
  if (al_rc != 0) {
    return al_rc;
  }

  const int lxm_rc = test_lxm_profile_identity_and_timing();
  if (lxm_rc != 0) {
    return lxm_rc;
  }

  puts("ok");
  return 0;
}
