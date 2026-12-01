/**
 * @file af_xdp.h
 * @author Omar Merroun
 * @brief AF_XDP socket API
 * @version 0.1
 * @date 2026-11-27
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef LS_AF_XDP_H
#define LS_AF_XDP_H

#include <linux/if_xdp.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

// The following two values are copied from ebpf.io example about XDP
// TODO : Dynamical sizing of the UMEM.
// chunk_size must verify the following condition : 2048 <= chunk_size <= SYS_PAGESIZE
// and it must be a power of 2.
const int ls_xdp_chunk_size = 4096;
const int ls_xdp_chunk_count = 4096;
const int ls_xdp_umem_len = ls_xdp_chunk_count * ls_xdp_chunk_count;
const int ls_xdp_ring_size = 512;

struct ls_xsk_config {
  uint32_t queue_id;    /**< default 0 */
  uint32_t chunk_size;
  uint32_t chunk_count;
  uint32_t headroom;
  uint32_t rx_size;
  uint32_t fill_size;
  uint16_t bind_flags;
};

struct ls_xsk_ring {
  void *addr;      /**< base address */
  size_t map_len; /**< off.X.desc + size * entry_size */

  /* pointers into mapping, computed from XDP_MMAP_OFFSETS */
  uint32_t *producer;
  uint32_t *consumer;
  uint32_t *flags;
  void *ring;      /**< ring entries (xsp_desc or uint64_t) */

  /* geometry */
  uint32_t size;
  uint32_t mask;

  /* local copies, to handle shared values (kernel/app) */
  uint32_t cached_prod;
  uint32_t cached_cons;
};

struct ls_xsk_umem {
  void *addr;   /**< allocated page-aligned base address to UMEM */
  size_t len;   /**< chunk_size * chunk_count */
  uint32_t chunk_size; /**< given to XDP_UMEM_REG */
  uint32_t chunk_count;
  uint32_t headroom;

  /* frames the app currently owns (not in any ring) */
  uint64_t *free_frames;  /**< stack of chunk addrs */
  uint32_t n_free;

  struct ls_xsk_ring fill_ctx; /* FILL belongs to UMEM */ 
};

struct ls_xsk_socket {
  int fd;
  int ifindix;
  uint32_t queue_id;
  uint16_t bind_flags;  /**< equals 0 for now (automatic) */
  uint16_t zerocopy;    /**< 0 for copy mode and 1 for ZC mode */

  struct ls_xsk_umem umem_ctx;
  struct ls_xsk_ring rx_ctx;   /**< RX/TX are owned by the socket */

  /* XDP side */
  int xsks_map_fd;      /**< XSKMAP */
  int prog_fd;          /**< or a bpf_link / libxdp handle to detach */
};

/**
 * \brief create and configure XDP socket filling a context struct.
 *
 * \param ctx xsk socket context structure to be filled
 * \param ifname interface name
 * \param cfg configuration struct
 * \return file descriptor of the created socket
 */
int ls_xsk_setup(struct ls_xsk_socket *ctx, const char *ifname, const struct ls_xsk_config *cfg);
void ls_xsk_close(struct ls_xsk_socket *xsk);
#endif

