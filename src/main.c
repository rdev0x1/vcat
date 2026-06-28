#include "vcat/chain.h"
#include "vcat/config.h"
#include "vcat/frame.h"
#include "vcat/log.h"
#include "vcat/net.h"
#include "vcat/timing.h"

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int signo)
{
  (void)signo;
  g_stop = 1;
}

static int install_signal_handlers(void)
{
  struct sigaction action;
  memset(&action, 0, sizeof(action));
  action.sa_handler = on_signal;
  sigemptyset(&action.sa_mask);
  return sigaction(SIGINT, &action, NULL) == 0 &&
         sigaction(SIGTERM, &action, NULL) == 0 ? 0 : -1;
}

static void usage(FILE *out, const char *argv0)
{
  fprintf(out,
          "usage: %s [--config FILE] [--iface IFACE] [--backend raw|af_xdp] "
          "[--cpu N] [--fifo PRIO] [--profile tm3|lxm] "
          "[--processing-ns N] [--once]\n",
          argv0);
}

static void busy_wait_remaining(uint64_t start_ns, uint64_t target_ns)
{
  if (target_ns == 0u) {
    return;
  }
  while (vcat_latency_elapsed_ns(start_ns) < target_ns) {
  }
}

static int parse_args(int argc, char **argv, struct vcat_config *cfg, bool *once)
{
  const char *config_path = NULL;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
      config_path = argv[++i];
    } else if (strcmp(argv[i], "--help") == 0) {
      usage(stdout, argv[0]);
      exit(0);
    }
  }

  if (config_path != NULL && vcat_config_load(config_path, cfg) != 0) {
    fprintf(stderr, "failed to load config: %s\n", config_path);
    return -1;
  }

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
      i++;
    } else if (strcmp(argv[i], "--iface") == 0 && i + 1 < argc) {
      (void)snprintf(cfg->ifname, sizeof(cfg->ifname), "%s", argv[++i]);
    } else if (strcmp(argv[i], "--backend") == 0 && i + 1 < argc) {
      if (vcat_net_backend_parse(argv[++i], &cfg->backend) != 0) {
        return -1;
      }
    } else if (strcmp(argv[i], "--cpu") == 0 && i + 1 < argc) {
      cfg->runtime.cpu = atoi(argv[++i]);
    } else if (strcmp(argv[i], "--fifo") == 0 && i + 1 < argc) {
      cfg->runtime.fifo_priority = atoi(argv[++i]);
    } else if (strcmp(argv[i], "--profile") == 0 && i + 1 < argc) {
      cfg->chain.device_profile = vcat_device_profile_by_name(argv[++i]);
      if (cfg->chain.device_profile == NULL) {
        return -1;
      }
    } else if (strcmp(argv[i], "--processing-ns") == 0 && i + 1 < argc) {
      cfg->chain.processing_time_ns = (uint32_t)atoi(argv[++i]);
    } else if (strcmp(argv[i], "--once") == 0) {
      *once = true;
    } else if (strcmp(argv[i], "--help") == 0) {
      usage(stdout, argv[0]);
      exit(0);
    } else {
      return -1;
    }
  }

  return 0;
}

int main(int argc, char **argv)
{
  struct vcat_config cfg;
  bool once = false;
  vcat_config_defaults(&cfg);

  if (parse_args(argc, argv, &cfg, &once) != 0) {
    usage(stderr, argv[0]);
    return 2;
  }

  if (install_signal_handlers() != 0) {
    perror("sigaction");
    return 1;
  }

  if (vcat_runtime_apply(&cfg.runtime) != 0) {
    vcat_log("WARN", "runtime tuning partially failed: %s", strerror(errno));
  }

  struct vcat_chain chain;
  if (vcat_chain_init(&chain, &cfg.chain) != 0) {
    vcat_log("ERROR", "failed to initialize simulated chain");
    return 1;
  }

  struct vcat_net_config net_cfg = {
    .ifname = cfg.ifname,
    .backend = cfg.backend,
  };
  struct vcat_net *net = NULL;
  if (vcat_net_open(&net_cfg, &net) != 0) {
    vcat_log("ERROR", "failed to open %s backend on %s",
             vcat_net_backend_name(cfg.backend), cfg.ifname);
    vcat_chain_destroy(&chain);
    return 1;
  }

  vcat_log("INFO", "started backend=%s iface=%s slaves=%zu profile=%s processing=%lluns",
           vcat_net_backend_name(cfg.backend), cfg.ifname, chain.slave_count,
           cfg.chain.device_profile != NULL ? cfg.chain.device_profile->name : "default",
           (unsigned long long)vcat_chain_processing_time_ns(&chain));

  uint8_t frame_buf[VCAT_MAX_FRAME_SIZE];
  while (!g_stop) {
    size_t len = 0;
    int rc = vcat_net_recv(net, frame_buf, sizeof(frame_buf), &len);
    const uint64_t rx_ns = vcat_clock_monotonic_ns();
    if (rc != 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("recv");
      break;
    }

    struct vcat_frame frame;
    if (vcat_frame_parse(frame_buf, len, &frame) == 0) {
      vcat_chain_process_frame(&chain, &frame);
      busy_wait_remaining(rx_ns, vcat_chain_processing_time_ns(&chain));
      (void)vcat_net_send(net, frame.bytes, frame.len);
    }

    if (once) {
      break;
    }
  }

  vcat_net_close(net);
  vcat_chain_destroy(&chain);
  return 0;
}
