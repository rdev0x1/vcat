#!/usr/bin/env python3
import argparse
import struct


ETH_P_ETHERCAT = 0x88A4


def main() -> int:
    parser = argparse.ArgumentParser(description="Dump raw EtherCAT frames from a binary file.")
    parser.add_argument("file")
    args = parser.parse_args()

    data = open(args.file, "rb").read()
    if len(data) < 16:
        print("file too small")
        return 1
    eth_type = struct.unpack("!H", data[12:14])[0]
    print(f"len={len(data)} eth_type=0x{eth_type:04x}")
    if eth_type == ETH_P_ETHERCAT:
        ecat_len_type = struct.unpack("<H", data[14:16])[0]
        print(f"ethercat_len={ecat_len_type & 0x07ff}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
