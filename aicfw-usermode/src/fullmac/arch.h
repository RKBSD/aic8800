/* arch.h stub for AIC8800 — provides IPC buffer sizes */
#ifndef ARCH_H
#define ARCH_H
#include <stdint.h>
#include <stdbool.h>

#define IPC_RXDESC_CNT      64
#define IPC_RADARBUF_CNT    16
#define IPC_MSGE2A_BUF_CNT  64
#define IPC_DBGBUF_CNT      16
#define IPC_RXBUF_CNT       64

#define NX_TXQ_CNT          5
#define CONFIG_USER_MAX     2
#define NX_REMOTE_STA_MAX   32
#define NX_TXDESC_CNT       64
#define NX_TXDESC_CNT0      32
#define NX_TXDESC_CNT1      16
#define NX_TXDESC_CNT2      8
#define NX_TXDESC_CNT3      8
#define NX_TX_MAX_RATES     4

#endif
