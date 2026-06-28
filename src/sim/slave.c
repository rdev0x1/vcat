#include "vcat/slave.h"

#include "vcat/datagram.h"
#include "vcat/ethercat.h"

#include "sim_internal.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static bool range_overlaps(uint32_t base, size_t len, uint32_t address, uint16_t access_len)
{
  if (len == 0u || access_len == 0u) {
    return false;
  }
  const uint32_t end = base + (uint32_t)len;
  const uint32_t access_end = address + access_len;
  return address < end && access_end > base;
}

static void copy_register_bytes(uint8_t *dst,
                                uint16_t request_ado,
                                uint16_t request_len,
                                uint16_t register_ado,
                                const uint8_t *src,
                                size_t src_len,
                                bool merge_or)
{
  const size_t request_start = request_ado;
  const size_t request_end = request_start + request_len;
  const size_t register_start = register_ado;
  const size_t register_end = register_start + src_len;
  if (request_ado >= register_end || request_end <= register_ado) {
    return;
  }

  const size_t start = request_start > register_start ? request_start : register_start;
  const size_t end = request_end < register_end ? request_end : register_end;
  for (size_t i = start; i < end; i++) {
    uint8_t *d = dst + (i - request_start);
    const uint8_t v = src[i - register_start];
    *d = merge_or ? (uint8_t)(*d | v) : v;
  }
}

static void fill_eeprom_data(struct vcat_slave *slave, uint8_t *data, uint16_t len, bool merge_or)
{
  const size_t byte_off = (size_t)slave->eeprom_word_address * 2u;
  for (uint16_t i = 0; i < len; i++) {
    const uint8_t v = byte_off + i < slave->eeprom_len ? slave->eeprom[byte_off + i] : 0u;
    data[i] = merge_or ? (uint8_t)(data[i] | v) : v;
  }
}

static void fill_register_read(struct vcat_slave *slave,
                               uint16_t ado,
                               uint8_t *data,
                               uint16_t len,
                               bool merge_or)
{
  if (len == 0u) {
    return;
  }

  uint8_t configured_station[2];
  uint8_t dl_status[2];
  uint8_t al_status[2];
  uint8_t dc_status[2];
  vcat_store_le16(configured_station, slave->station_address);
  vcat_store_le16(dl_status, 0x5a33u);
  vcat_store_le16(al_status, slave->al_status);
  vcat_store_le16(dc_status, 0x8022u);

  copy_register_bytes(data, ado, len, 0x0010u, configured_station, sizeof(configured_station), merge_or);
  copy_register_bytes(data, ado, len, 0x0110u, dl_status, sizeof(dl_status), merge_or);
  copy_register_bytes(data, ado, len, 0x0130u, al_status, sizeof(al_status), merge_or);
  copy_register_bytes(data, ado, len, 0x080cu, dc_status, sizeof(dc_status), merge_or);

  if (ado == 0x0503u && len >= 1u) {
    const uint8_t status = slave->eeprom_busy_reads > 0u ? 0x81u : 0x00u;
    data[0] = merge_or ? (uint8_t)(data[0] | status) : status;
    if (slave->eeprom_busy_reads > 0u) {
      slave->eeprom_busy_reads--;
    }
  } else if (ado == 0x0508u) {
    fill_eeprom_data(slave, data, len, merge_or);
  }
}

static void apply_register_write(struct vcat_slave *slave, uint16_t ado, const uint8_t *data, uint16_t len)
{
  if (ado == 0x0504u && len >= 2u) {
    slave->eeprom_word_address = vcat_load_le16(data);
  } else if (ado == 0x0503u && len >= 1u && (data[0] & 0x01u) != 0u) {
    slave->eeprom_busy_reads = 1u;
  } else if (ado == 0x0120u && len >= 2u) {
    const uint16_t state = (uint16_t)(vcat_load_le16(data) & 0x000fu);
    if (state == 0x0001u || state == 0x0002u || state == 0x0003u ||
        state == 0x0004u || state == 0x0008u) {
      slave->al_status = state;
    }
  }
}

int vcat_slave_init(struct vcat_slave *slave,
                    uint16_t station_address,
                    size_t pdo_len,
                    size_t eeprom_len,
                    const struct vcat_device_profile *profile,
                    uint32_t processing_time_ns)
{
  memset(slave, 0, sizeof(*slave));
  slave->station_address = station_address;
  slave->profile = profile;
  slave->processing_time_ns = processing_time_ns;
  slave->al_status = 0x0008u;
  slave->pdo_len = pdo_len;
  slave->eeprom_len = eeprom_len;
  slave->pdo = calloc(1u, pdo_len);
  slave->eeprom = calloc(1u, eeprom_len);
  if (slave->pdo == NULL || slave->eeprom == NULL) {
    vcat_slave_destroy(slave);
    return -1;
  }
  vcat_pdo_seed(slave->pdo, slave->pdo_len, (uint8_t)station_address);
  vcat_eeprom_seed(slave->eeprom, slave->eeprom_len, station_address, profile);
  return 0;
}

void vcat_slave_destroy(struct vcat_slave *slave)
{
  free(slave->pdo);
  free(slave->eeprom);
  memset(slave, 0, sizeof(*slave));
}

uint16_t vcat_slave_apply_datagram(struct vcat_slave *slave, const struct vcat_datagram *dg)
{
  switch (dg->cmd) {
  case VCAT_ECAT_CMD_APRD:
  case VCAT_ECAT_CMD_APWR:
  case VCAT_ECAT_CMD_APRW:
    if (dg->adp != 0u && dg->adp != slave->station_address) {
      return 0;
    }
    if (dg->cmd == VCAT_ECAT_CMD_APWR || dg->cmd == VCAT_ECAT_CMD_APRW) {
      apply_register_write(slave, dg->ado, dg->data, dg->length);
    }
    if (dg->cmd == VCAT_ECAT_CMD_APRD || dg->cmd == VCAT_ECAT_CMD_APRW) {
      fill_register_read(slave, dg->ado, dg->data, dg->length, false);
    }
    return 1;
  case VCAT_ECAT_CMD_FPRD:
  case VCAT_ECAT_CMD_FPWR:
  case VCAT_ECAT_CMD_FPRW:
    if (dg->adp != slave->station_address) {
      return 0;
    }
    if (dg->cmd == VCAT_ECAT_CMD_FPWR || dg->cmd == VCAT_ECAT_CMD_FPRW) {
      apply_register_write(slave, dg->ado, dg->data, dg->length);
    }
    if (dg->cmd == VCAT_ECAT_CMD_FPRD || dg->cmd == VCAT_ECAT_CMD_FPRW) {
      fill_register_read(slave, dg->ado, dg->data, dg->length, false);
    }
    return 1;
  case VCAT_ECAT_CMD_BRD:
  case VCAT_ECAT_CMD_BWR:
  case VCAT_ECAT_CMD_BRW:
    if (dg->cmd == VCAT_ECAT_CMD_BWR || dg->cmd == VCAT_ECAT_CMD_BRW) {
      apply_register_write(slave, dg->ado, dg->data, dg->length);
    }
    if (dg->cmd == VCAT_ECAT_CMD_BRD || dg->cmd == VCAT_ECAT_CMD_BRW) {
      fill_register_read(slave, dg->ado, dg->data, dg->length, true);
    }
    return 1;
  case VCAT_ECAT_CMD_LRD:
    if (range_overlaps(slave->logical_input_address, slave->logical_input_len, dg->address, dg->length) ||
        range_overlaps(slave->logical_diag_address, slave->logical_diag_len, dg->address, dg->length)) {
      return 1;
    }
    return 0;
  case VCAT_ECAT_CMD_LWR:
    if (range_overlaps(slave->logical_output_address, slave->logical_output_len, dg->address, dg->length)) {
      return 1;
    }
    return 0;
  case VCAT_ECAT_CMD_LRW:
    if (range_overlaps(slave->logical_input_address, slave->logical_input_len, dg->address, dg->length) ||
        range_overlaps(slave->logical_output_address, slave->logical_output_len, dg->address, dg->length) ||
        range_overlaps(slave->logical_diag_address, slave->logical_diag_len, dg->address, dg->length)) {
      return 1;
    }
    return 0;
  case VCAT_ECAT_CMD_ARMW:
  case VCAT_ECAT_CMD_FRMW:
    return dg->ado == 0x0910u ? 1 : 0;
  default:
    return 0;
  }
}
