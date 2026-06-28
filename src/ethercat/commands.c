#include "vcat/datagram.h"

#include "vcat/ethercat.h"

const char *vcat_ecat_cmd_name(uint8_t cmd)
{
  switch (cmd) {
  case VCAT_ECAT_CMD_NOP:
    return "NOP";
  case VCAT_ECAT_CMD_APRD:
    return "APRD";
  case VCAT_ECAT_CMD_APWR:
    return "APWR";
  case VCAT_ECAT_CMD_APRW:
    return "APRW";
  case VCAT_ECAT_CMD_FPRD:
    return "FPRD";
  case VCAT_ECAT_CMD_FPWR:
    return "FPWR";
  case VCAT_ECAT_CMD_FPRW:
    return "FPRW";
  case VCAT_ECAT_CMD_BRD:
    return "BRD";
  case VCAT_ECAT_CMD_BWR:
    return "BWR";
  case VCAT_ECAT_CMD_BRW:
    return "BRW";
  case VCAT_ECAT_CMD_LRD:
    return "LRD";
  case VCAT_ECAT_CMD_LWR:
    return "LWR";
  case VCAT_ECAT_CMD_LRW:
    return "LRW";
  case VCAT_ECAT_CMD_ARMW:
    return "ARMW";
  case VCAT_ECAT_CMD_FRMW:
    return "FRMW";
  default:
    return "UNKNOWN";
  }
}
