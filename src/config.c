#include "vcat/config.h"

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *trim(char *s)
{
  while (isspace((unsigned char)*s)) {
    s++;
  }
  if (*s == '\0') {
    return s;
  }
  char *end = s + strlen(s) - 1u;
  while (end > s && isspace((unsigned char)*end)) {
    *end = '\0';
    end--;
  }
  return s;
}

static void strip_comment(char *s)
{
  bool in_string = false;
  for (; *s != '\0'; s++) {
    if (*s == '"') {
      in_string = !in_string;
    } else if (*s == '#' && !in_string) {
      *s = '\0';
      return;
    }
  }
}

static int parse_int(const char *s, int *out)
{
  char *end = NULL;
  errno = 0;
  long v = strtol(s, &end, 0);
  if (errno != 0 || end == s) {
    return -1;
  }
  *out = (int)v;
  return 0;
}

static int parse_size(const char *s, size_t *out)
{
  int v = 0;
  if (parse_int(s, &v) != 0 || v < 0) {
    return -1;
  }
  *out = (size_t)v;
  return 0;
}

static int parse_bool(const char *s, bool *out)
{
  if (strcmp(s, "true") == 0) {
    *out = true;
    return 0;
  }
  if (strcmp(s, "false") == 0) {
    *out = false;
    return 0;
  }
  return -1;
}

static void parse_string(char *s, char *out, size_t out_len)
{
  s = trim(s);
  if (*s == '"') {
    s++;
    char *end = strchr(s, '"');
    if (end != NULL) {
      *end = '\0';
    }
  }
  (void)snprintf(out, out_len, "%s", s);
}

void vcat_config_defaults(struct vcat_config *cfg)
{
  memset(cfg, 0, sizeof(*cfg));
  (void)snprintf(cfg->ifname, sizeof(cfg->ifname), "%s", "eth1");
  cfg->backend = VCAT_NET_BACKEND_RAW;
  cfg->runtime.cpu = -1;
  cfg->runtime.fifo_priority = 0;
  cfg->runtime.lock_memory = true;
  cfg->chain.slave_count = 4;
  cfg->chain.station_base = 1001;
  cfg->chain.device_profile = vcat_device_profile_default();
  cfg->chain.processing_time_ns = 0;
  cfg->chain.pdo_bytes = 32;
  cfg->chain.eeprom_bytes = 2048;
  cfg->chain.logical_output_base = 0x01000000u;
  cfg->chain.logical_output_bytes = 0;
  cfg->chain.logical_output_slaves = 0;
  cfg->chain.logical_input_base = 0x02000000u;
  cfg->chain.logical_input_bytes = 0;
  cfg->chain.logical_input_slaves = 0;
  cfg->chain.logical_diag_base = 0x00080000u;
  cfg->chain.logical_diag_bytes = 0;
  cfg->chain.logical_diag_slaves = 0;
}

int vcat_config_load(const char *path, struct vcat_config *cfg)
{
  FILE *f = fopen(path, "r");
  if (f == NULL) {
    return -1;
  }

  enum { SEC_NONE, SEC_NETWORK, SEC_RUNTIME, SEC_SIMULATION } section = SEC_NONE;
  char line[512];
  while (fgets(line, sizeof(line), f) != NULL) {
    strip_comment(line);
    char *s = trim(line);
    if (*s == '\0') {
      continue;
    }
    if (strcmp(s, "[network]") == 0) {
      section = SEC_NETWORK;
      continue;
    }
    if (strcmp(s, "[runtime]") == 0) {
      section = SEC_RUNTIME;
      continue;
    }
    if (strcmp(s, "[simulation]") == 0) {
      section = SEC_SIMULATION;
      continue;
    }

    char *eq = strchr(s, '=');
    if (eq == NULL) {
      continue;
    }
    *eq = '\0';
    char *key = trim(s);
    char *value = trim(eq + 1);

    if (section == SEC_NETWORK && strcmp(key, "interface") == 0) {
      parse_string(value, cfg->ifname, sizeof(cfg->ifname));
    } else if (section == SEC_NETWORK && strcmp(key, "backend") == 0) {
      char backend[32];
      parse_string(value, backend, sizeof(backend));
      if (vcat_net_backend_parse(backend, &cfg->backend) != 0) {
        fclose(f);
        return -1;
      }
    } else if (section == SEC_RUNTIME && strcmp(key, "cpu") == 0) {
      (void)parse_int(value, &cfg->runtime.cpu);
    } else if (section == SEC_RUNTIME && strcmp(key, "fifo_priority") == 0) {
      (void)parse_int(value, &cfg->runtime.fifo_priority);
    } else if (section == SEC_RUNTIME && strcmp(key, "mlock") == 0) {
      (void)parse_bool(value, &cfg->runtime.lock_memory);
    } else if (section == SEC_SIMULATION && strcmp(key, "slave_count") == 0) {
      (void)parse_size(value, &cfg->chain.slave_count);
    } else if (section == SEC_SIMULATION && strcmp(key, "station_base") == 0) {
      int base = 0;
      if (parse_int(value, &base) == 0) {
        cfg->chain.station_base = (uint16_t)base;
      }
    } else if (section == SEC_SIMULATION && strcmp(key, "device_profile") == 0) {
      char profile_name[32];
      parse_string(value, profile_name, sizeof(profile_name));
      cfg->chain.device_profile = vcat_device_profile_by_name(profile_name);
      if (cfg->chain.device_profile == NULL) {
        fclose(f);
        return -1;
      }
    } else if (section == SEC_SIMULATION && strcmp(key, "processing_time_ns") == 0) {
      int ns = 0;
      if (parse_int(value, &ns) == 0 && ns >= 0) {
        cfg->chain.processing_time_ns = (uint32_t)ns;
      }
    } else if (section == SEC_SIMULATION && strcmp(key, "pdo_bytes") == 0) {
      (void)parse_size(value, &cfg->chain.pdo_bytes);
    } else if (section == SEC_SIMULATION && strcmp(key, "eeprom_bytes") == 0) {
      (void)parse_size(value, &cfg->chain.eeprom_bytes);
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_output_base") == 0) {
      int base = 0;
      if (parse_int(value, &base) == 0) {
        cfg->chain.logical_output_base = (uint32_t)base;
      }
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_output_bytes") == 0) {
      (void)parse_size(value, &cfg->chain.logical_output_bytes);
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_output_slaves") == 0) {
      (void)parse_size(value, &cfg->chain.logical_output_slaves);
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_input_base") == 0) {
      int base = 0;
      if (parse_int(value, &base) == 0) {
        cfg->chain.logical_input_base = (uint32_t)base;
      }
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_input_bytes") == 0) {
      (void)parse_size(value, &cfg->chain.logical_input_bytes);
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_input_slaves") == 0) {
      (void)parse_size(value, &cfg->chain.logical_input_slaves);
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_diag_base") == 0) {
      int base = 0;
      if (parse_int(value, &base) == 0) {
        cfg->chain.logical_diag_base = (uint32_t)base;
      }
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_diag_bytes") == 0) {
      (void)parse_size(value, &cfg->chain.logical_diag_bytes);
    } else if (section == SEC_SIMULATION && strcmp(key, "logical_diag_slaves") == 0) {
      (void)parse_size(value, &cfg->chain.logical_diag_slaves);
    }
  }

  fclose(f);
  return 0;
}
