#!/usr/bin/env python3
import argparse


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate a vcat slave-chain config.")
    parser.add_argument("count", type=int)
    parser.add_argument("--iface", default="eth1")
    parser.add_argument("--cpu", type=int, default=3)
    parser.add_argument("--station-base", type=int, default=1000)
    parser.add_argument("--profile", choices=("tm3", "lxm"), default="tm3")
    parser.add_argument("--processing-time-ns", type=int, default=0)
    parser.add_argument("--pdo-bytes", type=int, default=32)
    parser.add_argument("--eeprom-bytes", type=int, default=2048)
    args = parser.parse_args()

    print("[network]")
    print(f'interface = "{args.iface}"')
    print('backend = "raw"')
    print()
    print("[runtime]")
    print(f"cpu = {args.cpu}")
    print("fifo_priority = 80")
    print("mlock = true")
    print()
    print("[simulation]")
    print(f"slave_count = {args.count}")
    print(f"station_base = {args.station_base}")
    print(f'device_profile = "{args.profile}"')
    print(f"processing_time_ns = {args.processing_time_ns}")
    print(f"pdo_bytes = {args.pdo_bytes}")
    print(f"eeprom_bytes = {args.eeprom_bytes}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
