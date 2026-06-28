#!/bin/sh
set -eu

iface=${1:-eth1}

ip link set "$iface" up
ethtool -K "$iface" gro off gso off tso off lro off rxvlan off txvlan off || true
ethtool -C "$iface" rx-usecs 0 tx-usecs 0 || true
ip link set "$iface" promisc on
