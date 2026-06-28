#ifndef VCAT_NET_H
#define VCAT_NET_H

#include <stddef.h>
#include <stdint.h>

enum vcat_net_backend {
  VCAT_NET_BACKEND_RAW,
  VCAT_NET_BACKEND_AF_XDP,
};

struct vcat_net_config {
  const char *ifname;
  enum vcat_net_backend backend;
};

struct vcat_net;

const char *vcat_net_backend_name(enum vcat_net_backend backend);
int vcat_net_backend_parse(const char *text, enum vcat_net_backend *backend);
int vcat_net_open(const struct vcat_net_config *cfg, struct vcat_net **out);
void vcat_net_close(struct vcat_net *net);
int vcat_net_recv(struct vcat_net *net, uint8_t *buf, size_t cap, size_t *len);
int vcat_net_send(struct vcat_net *net, const uint8_t *buf, size_t len);

#endif
