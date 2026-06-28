#include "vcat/config.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int write_config(char *path)
{
  int fd = mkstemp(path);
  if (fd < 0) {
    return -1;
  }

  FILE *f = fdopen(fd, "w");
  if (f == NULL) {
    close(fd);
    return -1;
  }

  fputs(
    "[network]\n"
    "interface = \"enx-test0\"\n"
    "backend = \"raw\"\n"
    "\n"
    "[runtime]\n"
    "cpu = 19\n"
    "fifo_priority = 80\n"
    "mlock = false\n"
    "\n"
    "[simulation]\n"
    "slave_count = 120\n"
    "station_base = 1001\n"
    "device_profile = \"lxm\"\n"
    "processing_time_ns = 1750\n"
    "pdo_bytes = 32\n"
    "eeprom_bytes = 2048\n"
    "logical_output_base = 0x01000000\n"
    "logical_output_bytes = 38\n"
    "logical_output_slaves = 5\n"
    "logical_input_base = 0x02000000\n"
    "logical_input_bytes = 40\n"
    "logical_input_slaves = 5\n"
    "logical_diag_base = 0x00080000\n"
    "logical_diag_bytes = 8\n"
    "logical_diag_slaves = 8\n",
    f);

  return fclose(f);
}

static int test_defaults(void)
{
  struct vcat_config cfg;
  vcat_config_defaults(&cfg);

  if (strcmp(cfg.ifname, "eth1") != 0 ||
      cfg.backend != VCAT_NET_BACKEND_RAW ||
      cfg.runtime.cpu != -1 ||
      cfg.runtime.fifo_priority != 0 ||
      !cfg.runtime.lock_memory ||
      cfg.chain.slave_count != 4u ||
      cfg.chain.station_base != 1001u ||
      cfg.chain.device_profile == NULL ||
      strcmp(cfg.chain.device_profile->name, "tm3") != 0 ||
      cfg.chain.processing_time_ns != 0u ||
      cfg.chain.logical_output_base != 0x01000000u ||
      cfg.chain.logical_input_base != 0x02000000u ||
      cfg.chain.logical_diag_base != 0x00080000u) {
    return 1;
  }
  return 0;
}

static int test_load(void)
{
  char path[] = "/tmp/vcat-config-test-XXXXXX";
  if (write_config(path) != 0) {
    return 10;
  }

  struct vcat_config cfg;
  vcat_config_defaults(&cfg);
  if (vcat_config_load(path, &cfg) != 0) {
    unlink(path);
    return 11;
  }
  unlink(path);

  if (strcmp(cfg.ifname, "enx-test0") != 0 ||
      cfg.backend != VCAT_NET_BACKEND_RAW ||
      cfg.runtime.cpu != 19 ||
      cfg.runtime.fifo_priority != 80 ||
      cfg.runtime.lock_memory ||
      cfg.chain.slave_count != 120u ||
      cfg.chain.station_base != 1001u ||
      cfg.chain.device_profile == NULL ||
      strcmp(cfg.chain.device_profile->name, "lxm") != 0 ||
      cfg.chain.processing_time_ns != 1750u ||
      cfg.chain.pdo_bytes != 32u ||
      cfg.chain.eeprom_bytes != 2048u ||
      cfg.chain.logical_output_base != 0x01000000u ||
      cfg.chain.logical_output_bytes != 38u ||
      cfg.chain.logical_output_slaves != 5u ||
      cfg.chain.logical_input_base != 0x02000000u ||
      cfg.chain.logical_input_bytes != 40u ||
      cfg.chain.logical_input_slaves != 5u ||
      cfg.chain.logical_diag_base != 0x00080000u ||
      cfg.chain.logical_diag_bytes != 8u ||
      cfg.chain.logical_diag_slaves != 8u) {
    return 12;
  }
  return 0;
}

int main(void)
{
  int rc = test_defaults();
  if (rc != 0) {
    return rc;
  }
  rc = test_load();
  if (rc != 0) {
    return rc;
  }
  puts("ok");
  return 0;
}
