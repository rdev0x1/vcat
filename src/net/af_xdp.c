#include "vcat/net.h"

#include "net_internal.h"

#include <errno.h>

int vcat_af_xdp_open(const struct vcat_net_config *cfg, struct vcat_net **out)
{
  (void)cfg;
  (void)out;
  errno = ENOTSUP;
  return -1;
}
