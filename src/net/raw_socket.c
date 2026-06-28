#include "vcat/net.h"

#include "vcat/ethercat.h"

#include "net_internal.h"

#include <arpa/inet.h>
#include <errno.h>
#include <linux/if_packet.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

struct vcat_net {
  int fd;
  int ifindex;
  enum vcat_net_backend backend;
};

const char *vcat_net_backend_name(enum vcat_net_backend backend)
{
  switch (backend) {
  case VCAT_NET_BACKEND_RAW:
    return "raw";
  case VCAT_NET_BACKEND_AF_XDP:
    return "af_xdp";
  default:
    return "unknown";
  }
}

int vcat_net_backend_parse(const char *text, enum vcat_net_backend *backend)
{
  if (strcmp(text, "raw") == 0) {
    *backend = VCAT_NET_BACKEND_RAW;
    return 0;
  }
  if (strcmp(text, "af_xdp") == 0 || strcmp(text, "xdp") == 0) {
    *backend = VCAT_NET_BACKEND_AF_XDP;
    return 0;
  }
  return -1;
}

static int raw_open(const struct vcat_net_config *cfg, struct vcat_net **out)
{
  int fd = socket(AF_PACKET, SOCK_RAW, htons(VCAT_ETH_P_ETHERCAT));
  if (fd < 0) {
    return -1;
  }

  const unsigned int ifindex = if_nametoindex(cfg->ifname);
  if (ifindex == 0u) {
    close(fd);
    return -1;
  }

  struct sockaddr_ll addr;
  memset(&addr, 0, sizeof(addr));
  addr.sll_family = AF_PACKET;
  addr.sll_protocol = htons(VCAT_ETH_P_ETHERCAT);
  addr.sll_ifindex = (int)ifindex;

  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    close(fd);
    return -1;
  }

  struct vcat_net *net = calloc(1u, sizeof(*net));
  if (net == NULL) {
    close(fd);
    return -1;
  }
  net->fd = fd;
  net->ifindex = (int)ifindex;
  net->backend = VCAT_NET_BACKEND_RAW;
  *out = net;
  return 0;
}

int vcat_net_open(const struct vcat_net_config *cfg, struct vcat_net **out)
{
  if (cfg->backend == VCAT_NET_BACKEND_AF_XDP) {
    return vcat_af_xdp_open(cfg, out);
  }
  return raw_open(cfg, out);
}

void vcat_net_close(struct vcat_net *net)
{
  if (net == NULL) {
    return;
  }
  if (net->fd >= 0) {
    (void)close(net->fd);
  }
  free(net);
}

int vcat_net_recv(struct vcat_net *net, uint8_t *buf, size_t cap, size_t *len)
{
  for (;;) {
    struct sockaddr_ll addr;
    socklen_t addr_len = sizeof(addr);
    ssize_t n = recvfrom(net->fd, buf, cap, 0, (struct sockaddr *)&addr, &addr_len);
    if (n < 0) {
      return -1;
    }
    if (addr.sll_pkttype == PACKET_OUTGOING) {
      continue;
    }
    *len = (size_t)n;
    return 0;
  }
}

int vcat_net_send(struct vcat_net *net, const uint8_t *buf, size_t len)
{
  ssize_t n = send(net->fd, buf, len, 0);
  if (n < 0) {
    return -1;
  }
  return (size_t)n == len ? 0 : -1;
}
