#include "net_internal.h"

#include <errno.h>

int vcat_xdp_load(const char *ifname)
{
  (void)ifname;
  errno = ENOTSUP;
  return -1;
}
