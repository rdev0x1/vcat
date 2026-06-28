#include "vcat/chain.h"

#include "vcat/datagram.h"
#include "vcat/ethercat.h"

#include <stdlib.h>
#include <string.h>

static size_t active_participants(size_t configured, size_t slave_count)
{
  if (configured == 0u || configured > slave_count) {
    return slave_count;
  }
  return configured;
}

static void assign_domain(uint32_t base,
                          size_t bytes,
                          size_t participants,
                          size_t index,
                          uint32_t *slave_base,
                          size_t *slave_len)
{
  *slave_base = 0;
  *slave_len = 0;
  if (bytes == 0u || index >= participants || participants == 0u) {
    return;
  }

  const size_t start = (index * bytes) / participants;
  const size_t end = ((index + 1u) * bytes) / participants;
  *slave_base = base + (uint32_t)start;
  *slave_len = end - start;
}

static bool is_position_addressed(uint8_t cmd)
{
  switch (cmd) {
  case VCAT_ECAT_CMD_APRD:
  case VCAT_ECAT_CMD_APWR:
  case VCAT_ECAT_CMD_APRW:
  case VCAT_ECAT_CMD_ARMW:
  case VCAT_ECAT_CMD_BRD:
  case VCAT_ECAT_CMD_BWR:
  case VCAT_ECAT_CMD_BRW:
    return true;
  default:
    return false;
  }
}

static uint16_t process_auto_increment(struct vcat_chain *chain, struct vcat_datagram *dg)
{
  uint16_t wkc = 0;
  uint16_t adp = dg->adp;
  for (size_t s = 0; s < chain->slave_count; s++) {
    if (dg->cmd == VCAT_ECAT_CMD_ARMW) {
      wkc = (uint16_t)(wkc + vcat_slave_apply_datagram(&chain->slaves[s], dg));
    } else if (adp == 0u) {
      struct vcat_datagram selected = *dg;
      selected.adp = 0u;
      selected.address = (uint32_t)selected.ado << 16;
      wkc = (uint16_t)(wkc + vcat_slave_apply_datagram(&chain->slaves[s], &selected));
    }
    adp = (uint16_t)(adp + 1u);
  }
  return wkc;
}

int vcat_chain_init(struct vcat_chain *chain, const struct vcat_chain_config *cfg)
{
  memset(chain, 0, sizeof(*chain));
  chain->slaves = calloc(cfg->slave_count, sizeof(chain->slaves[0]));
  if (chain->slaves == NULL) {
    return -1;
  }
  chain->slave_count = cfg->slave_count;

  const struct vcat_device_profile *profile = cfg->device_profile;
  if (profile == NULL) {
    profile = vcat_device_profile_default();
  }
  const uint32_t processing_time_ns =
    cfg->processing_time_ns != 0u ? cfg->processing_time_ns : profile->processing_time_ns;

  const size_t output_participants = active_participants(cfg->logical_output_slaves, cfg->slave_count);
  const size_t input_participants = active_participants(cfg->logical_input_slaves, cfg->slave_count);
  const size_t diag_participants = active_participants(cfg->logical_diag_slaves, cfg->slave_count);

  for (size_t i = 0; i < cfg->slave_count; i++) {
    const uint16_t station = (uint16_t)(cfg->station_base + i);
    if (vcat_slave_init(&chain->slaves[i], station, cfg->pdo_bytes, cfg->eeprom_bytes,
                        profile, processing_time_ns) != 0) {
      vcat_chain_destroy(chain);
      return -1;
    }
    chain->processing_time_ns += processing_time_ns;
    assign_domain(cfg->logical_output_base, cfg->logical_output_bytes, output_participants,
                  i, &chain->slaves[i].logical_output_address,
                  &chain->slaves[i].logical_output_len);
    assign_domain(cfg->logical_input_base, cfg->logical_input_bytes, input_participants,
                  i, &chain->slaves[i].logical_input_address,
                  &chain->slaves[i].logical_input_len);
    assign_domain(cfg->logical_diag_base, cfg->logical_diag_bytes, diag_participants,
                  i, &chain->slaves[i].logical_diag_address,
                  &chain->slaves[i].logical_diag_len);
  }
  return 0;
}

void vcat_chain_destroy(struct vcat_chain *chain)
{
  if (chain->slaves != NULL) {
    for (size_t i = 0; i < chain->slave_count; i++) {
      vcat_slave_destroy(&chain->slaves[i]);
    }
  }
  free(chain->slaves);
  memset(chain, 0, sizeof(*chain));
}

void vcat_chain_process_frame(struct vcat_chain *chain, struct vcat_frame *frame)
{
  for (size_t d = 0; d < frame->datagram_count; d++) {
    struct vcat_datagram *dg = &frame->datagrams[d];
    uint16_t wkc = 0;
    if (dg->cmd == VCAT_ECAT_CMD_APRD ||
        dg->cmd == VCAT_ECAT_CMD_APWR ||
        dg->cmd == VCAT_ECAT_CMD_APRW ||
        dg->cmd == VCAT_ECAT_CMD_ARMW) {
      wkc = process_auto_increment(chain, dg);
    } else {
      for (size_t s = 0; s < chain->slave_count; s++) {
        wkc = (uint16_t)(wkc + vcat_slave_apply_datagram(&chain->slaves[s], dg));
      }
    }
    if (is_position_addressed(dg->cmd)) {
      vcat_datagram_add_adp(dg, (uint16_t)chain->slave_count);
    }
    vcat_datagram_add_wkc(dg, wkc);
  }
}

uint64_t vcat_chain_processing_time_ns(const struct vcat_chain *chain)
{
  return chain != NULL ? chain->processing_time_ns : 0u;
}
