# vcat

`vcat` is an EtherCAT slave-chain simulator intended for Linux hosts where a
single isolated CPU core and a dedicated NIC are reserved for deterministic
packet handling.

The first implementation provides a clean user-space raw-socket backend and a
stable internal model for simulating many slaves. The AF_XDP/XDP path is kept
behind explicit CMake options so the simulator can compile and run before the
kernel-bypass path is completed.

## Goals

- Simulate large EtherCAT chains, for example 100 to 120 slaves.
- Keep the hot path allocation-free after startup.
- Support a raw socket backend first, then AF_XDP for low-latency deployments.
- Make RT tuning explicit: CPU affinity, scheduler policy, memory locking and
  NIC setup live in separate scripts/modules.
- Use BSD 2-Clause licensing.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Optional AF_XDP/libbpf skeleton:

```sh
cmake -S . -B build -DVCAT_ENABLE_XDP=ON
cmake --build build
```

## Debian Package

Build and test a Debian binary package:

```sh
./scripts/build-deb.sh
```

The generated package is written under `build-deb/`, for example:

```text
build-deb/vcat_0.1.0_amd64.deb
```

Installed paths:

- `/usr/bin/vcat`
- `/etc/vcat/*.toml`
- `/usr/share/vcat/scripts`
- `/usr/share/vcat/tools`
- `/usr/share/doc/vcat`

## Run

Raw socket mode needs `CAP_NET_RAW` or root:

```sh
sudo ./build/src/vcat --config configs/minimal.toml --iface eth1
```

For a larger chain:

```sh
sudo ./build/src/vcat --config configs/120-slaves.toml --iface eth1 --cpu 3 --fifo 80
```

The simulated device identity is selected in the config:

```toml
[simulation]
device_profile = "tm3"       # "tm3" or "lxm"
processing_time_ns = 0       # 0 uses the profile default
```

Profile defaults are currently:

- `tm3`: TM3BCECT identity from capture, 1250 ns per slave.
- `lxm`: LXM identity from capture, 1500 ns per slave.

The configured processing time is a minimum chain delay. `vcat` responds
immediately when user-space processing already took longer than the configured
total.

## Current EtherCAT Model

The simulator recognizes EtherCAT Ethernet frames (`0x88a4`), parses datagrams,
and updates the working counter for supported command classes. It models a
chain of slaves with configurable count, station base, PDO byte size and
EEPROM byte size. The model is intentionally conservative and deterministic;
protocol coverage should be extended with tests as master behavior is captured.

The frame layout matches the frames from the earlier EtherCAT captures:

- Ethernet header with EtherType `0x88a4`.
- EtherCAT header: 11-bit payload length and EtherCAT type `1`.
- Datagram header: command, index, ADP, ADO/logical address, length flags and IRQ.
- Datagram payload followed by the 16-bit working counter.

`vcat` mutates the received frame in place, just like a real slave path would:
payload bytes are read or written by the simulated chain, WKC is updated, and
the same frame buffer is transmitted back.

## Repository Layout

- `include/vcat`: public internal headers.
- `src/ethercat`: frame and datagram parsing.
- `src/sim`: slave and chain simulation.
- `src/net`: raw socket and AF_XDP backend boundary.
- `src/timing`: RT setup helpers.
- `xdp`: future XDP program and shared definitions.
- `tools`: small helper scripts for configs and capture/stat inspection.
- `scripts`: host setup and run helpers.
