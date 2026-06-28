#ifndef VCAT_CONFIG_H
#define VCAT_CONFIG_H

#include "vcat/chain.h"
#include "vcat/net.h"
#include "vcat/timing.h"

struct vcat_config {
  char ifname[64];
  enum vcat_net_backend backend;
  struct vcat_runtime_config runtime;
  struct vcat_chain_config chain;
};

void vcat_config_defaults(struct vcat_config *cfg);
int vcat_config_load(const char *path, struct vcat_config *cfg);

#endif
