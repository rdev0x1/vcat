#ifndef VCAT_NET_INTERNAL_H
#define VCAT_NET_INTERNAL_H

#include "vcat/net.h"

int vcat_af_xdp_open(const struct vcat_net_config *cfg, struct vcat_net **out);
int vcat_xdp_load(const char *ifname);

#endif
