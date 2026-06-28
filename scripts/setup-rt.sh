#!/bin/sh
set -eu

cpu=${1:-3}

echo "Requested runtime CPU: $cpu"
echo "Recommended kernel args: isolcpus=$cpu nohz_full=$cpu rcu_nocbs=$cpu threadirqs"
echo "Run vcat with: --cpu $cpu --fifo 80"
