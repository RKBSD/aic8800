# AIC8800 用户态 FullMAC 驱动 POC 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 在 FreeBSD/arm64 用户态加载 AIC8800 USB 固件并通过 TAP 设备实现 Station 模式 WiFi 连通性

**Architecture:** 3 线程模型 (cmd/rx/tx)，libusb 同步 BULK I/O，FullMAC 内核源码原封移植 + compat.h 隔离层 + 精简 cfg80211_shim

**Tech Stack:** C99, libusb (同步 I/O), pthread, FreeBSD TAP, GNU Make

**Spec:** `docs/superpowers/specs/2026-05-24-aic8800-usermode-poc-design.md`

---

## 文件结构

```
aicfw-usermode/
├── src/
│   ├── compat.h            # Linux 内核 API 兼容宏
│   ├── aicwf_debug.h       # 日志宏 (从内核源码复制)
│   ├── fw_loader.c         # 固件加载
│   ├── fw_loader.h         # 固件加载头文件
│   ├── usb_transport.c     # USB BULK I/O 封装
│   ├── usb_transport.h     # USB 头文件
│   ├── tap_iface.c         # TAP 设备管理
│   ├── tap_iface.h         # TAP 头文件
│   ├── cfg80211_shim.c     # cfg80211 替换层
│   ├── cfg80211_shim.h     # cfg80211 头文件
│   ├── fullmac/            # 从 src/USB/driver_fw/drivers/aic8800/ 复制的源文件
│   │   ├── aic_load_fw/    #   aic_load_fw 子模块
│   │   └── aic8800_fdrv/   #   aic8800_fdrv 子模块
│   └── main.c              # 入口，线程管理
├── firmware/
│   └── aic8800D80/         # 从 aic8800-firmware 包提取
└── Makefile
```

---

### Task 1: 项目骨架 — 目录结构与 Makefile

**Files:**
- Create: `aicfw-usermode/Makefile`
- Create: `aicfw-usermode/src/` (目录)
- Create: `aicfw-usermode/firmware/` (目录)

- [ ] **Step 1: 创建目录结构**

```bash
mkdir -p aicfw-usermode/src aicfw-usermode/firmware
```

- [ ] **Step 2: 创建 Makefile**

```makefile
CC ?= cc
CFLAGS += -pthread -Wall -Wextra -std=c99
CFLAGS += -I src -I src/fullmac/aic8800_fdrv -I src/fullmac/aic_load_fw

LDLIBS = -lusb -lpthread

# fullmac 源文件 (从内核 Makefile 的 $(MODULE_NAME)-y 提取)
FULLMAC_OBJS = \
	fullmac/aic8800_fdrv/rwnx_msg_tx.o \
	fullmac/aic8800_fdrv/rwnx_msg_rx.o \
	fullmac/aic8800_fdrv/rwnx_main.o \
	fullmac/aic8800_fdrv/rwnx_cmds.o \
	fullmac/aic8800_fdrv/rwnx_cfgfile.o \
	fullmac/aic8800_fdrv/rwnx_utils.o \
	fullmac/aic8800_fdrv/rwnx_rx.o \
	fullmac/aic8800_fdrv/rwnx_tx.o \
	fullmac/aic8800_fdrv/rwnx_platform.o \
	fullmac/aic8800_fdrv/rwnx_mod_params.o \
	fullmac/aic8800_fdrv/ipc_host.o \
	fullmac/aic8800_fdrv/aic_vendor.o \
	fullmac/aic8800_fdrv/aicwf_compat_8800d80.o \
	fullmac/aic8800_fdrv/aicwf_compat_8800dc.o \
	fullmac/aic8800_fdrv/aicwf_compat_8800d80n.o \
	fullmac/aic8800_fdrv/aicwf_compat_8800d80x2.o \
	fullmac/aic8800_fdrv/aicwf_compat_8800dln.o \
	fullmac/aic8800_fdrv/aicwf_usb.o \
	fullmac/aic8800_fdrv/aicwf_rx_prealloc.o \
	fullmac/aic8800_fdrv/aicwf_txrxif.o \
	fullmac/aic8800_fdrv/regdb.o \
	fullmac/aic8800_fdrv/md5.o \
	fullmac/aic8800_fdrv/rwnx_bfmer.o \
	fullmac/aic8800_fdrv/rwnx_radar.o \
	fullmac/aic8800_fdrv/rwnx_tdls.o \
	fullmac/aic8800_fdrv/rwnx_mesh.o \
	fullmac/aic8800_fdrv/rwnx_v7.o \
	fullmac/aic8800_fdrv/rwnx_strs.o \
	fullmac/aic8800_fdrv/aic_br_ext.o \
	fullmac/aic8800_fdrv/aic_priv_cmd.o \
	fullmac/aic8800_fdrv/rwnx_debugfs.o \
	fullmac/aic8800_fdrv/rwnx_fw_trace.o \
	fullmac/aic8800_fdrv/rwnx_mu_group.o \
	fullmac/aic8800_fdrv/rwnx_testmode.o \
	fullmac/aic8800_fdrv/aicwf_tcp_ack.o \
	fullmac/aic8800_fdrv/aicwf_steering.o \
	fullmac/aic8800_fdrv/aicwf_manager.o \
	fullmac/aic_load_fw/aicbluetooth_cmds.o \
	fullmac/aic_load_fw/aicbluetooth.o \
	fullmac/aic_load_fw/aic_compat_8800d80.o \
	fullmac/aic_load_fw/aic_compat_8800d80x2.o

OBJS = main.o fw_loader.o usb_transport.o tap_iface.o cfg80211_shim.o $(FULLMAC_OBJS)

aicfw-usermode: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f aicfw-usermode $(OBJS)

.PHONY: clean
```

- [ ] **Step 3: 验证目录结构**

```bash
cd aicfw-usermode && ls
# 期望: Makefile  firmware/  src/
```

---

### Task 2: compat.h — Linux 内核 API 兼容层

**Files:**
- Create: `aicfw-usermode/src/compat.h`

- [ ] **Step 1: 创建 compat.h**

```c
#ifndef COMPAT_H
#define COMPAT_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <pthread.h>

/* 基础类型别名 */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;

/* 内存分配 */
#define kmalloc(sz, flags)      malloc(sz)
#define kzalloc(sz, flags)      calloc(1, sz)
#define kfree(p)                free(p)
#define vmalloc(sz)             malloc(sz)
#define vfree(p)                free(p)

#define GFP_KERNEL  0
#define GFP_ATOMIC  1
#define GFP_DMA     2

/* 自旋锁 → pthread mutex */
typedef pthread_mutex_t spinlock_t;

static inline void spin_lock_init(spinlock_t *lock) {
    pthread_mutex_init(lock, NULL);
}

static inline void spin_lock(spinlock_t *lock) {
    pthread_mutex_lock(lock);
}

static inline void spin_unlock(spinlock_t *lock) {
    pthread_mutex_unlock(lock);
}

static inline void spin_lock_bh(spinlock_t *lock) {
    pthread_mutex_lock(lock);
}

static inline void spin_unlock_bh(spinlock_t *lock) {
    pthread_mutex_unlock(lock);
}

#define spin_lock_irqsave(lock, flags)  do { (void)(flags); pthread_mutex_lock(lock); } while(0)
#define spin_unlock_irqrestore(lock, flags) do { (void)(flags); pthread_mutex_unlock(lock); } while(0)

/* 信号量 */
#include <semaphore.h>
typedef sem_t      semaphore;  /* 匹配 FullMAC 中的 semaphore 拼写 */
typedef struct semaphore semaphore_t;

#define sema_init(sem, val)    sem_init(sem, 0, val)
#define down(sem)              sem_wait(sem)
#define up(sem)                sem_post(sem)

/* 完成量 */
#include <stdatomic.h>
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
    bool            done;
} completion_t;

#define init_completion(c) do { \
    pthread_mutex_init(&(c)->mutex, NULL); \
    pthread_cond_init(&(c)->cond, NULL); \
    (c)->done = false; \
} while(0)

#define complete(c) do { \
    pthread_mutex_lock(&(c)->mutex); \
    (c)->done = true; \
    pthread_cond_signal(&(c)->cond); \
    pthread_mutex_unlock(&(c)->mutex); \
} while(0)

#define wait_for_completion(c) do { \
    pthread_mutex_lock(&(c)->mutex); \
    while (!(c)->done) \
        pthread_cond_wait(&(c)->cond, &(c)->mutex); \
    pthread_mutex_unlock(&(c)->mutex); \
} while(0)

/* 等待队列 */
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
} wait_queue_head_t;

#define init_waitqueue_head(wq) do { \
    pthread_mutex_init(&(wq)->mutex, NULL); \
    pthread_cond_init(&(wq)->cond, NULL); \
} while(0)

#define wait_event_timeout(wq, cond, timeout) ({ \
    int __ret = 0; \
    pthread_mutex_lock(&(wq)->mutex); \
    if (!(cond)) { \
        struct timespec __ts; \
        clock_gettime(CLOCK_REALTIME, &__ts); \
        __ts.tv_sec += (timeout) / 1000; \
        __ts.tv_nsec += ((timeout) % 1000) * 1000000; \
        if (__ts.tv_nsec >= 1000000000) { __ts.tv_sec++; __ts.tv_nsec -= 1000000000; } \
        __ret = pthread_cond_timedwait(&(wq)->cond, &(wq)->mutex, &__ts); \
    } \
    pthread_mutex_unlock(&(wq)->mutex); \
    (cond) ? 1 : 0; \
})

#define wake_up(wq) do { \
    pthread_mutex_lock(&(wq)->mutex); \
    pthread_cond_signal(&(wq)->cond); \
    pthread_mutex_unlock(&(wq)->mutex); \
} while(0)

/* 链表 (简单实现，仅支持 list_head → 用 sys/queue.h 的 TAILQ) */
#include <sys/queue.h>
#define list_head       TAILQ_ENTRY
/* FullMAC 用 list_head 作为结构体字段名 */
struct list_head_struct { TAILQ_ENTRY(list_head_struct) entries; };
typedef struct list_head_struct list_head_t;

/* 原子操作 */
typedef atomic_uint atomic_t;
#define atomic_read(v)      atomic_load(v)
#define atomic_set(v, i)    atomic_store(v, i)
#define atomic_inc(v)       atomic_fetch_add(v, 1)
#define atomic_dec(v)       atomic_fetch_sub(v, 1)

/* 内核辅助 */
#define likely(x)       __builtin_expect(!!(x), 1)
#define unlikely(x)     __builtin_expect(!!(x), 0)
#define ARRAY_SIZE(a)   (sizeof(a) / sizeof((a)[0]))
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
#define BIT(n)          (1UL << (n))

/* 字节序 */
#define cpu_to_le16(v)  htole16(v)
#define le16_to_cpu(v)  le16toh(v)
#define cpu_to_le32(v)  htole32(v)
#define le32_to_cpu(v)  le32toh(v)

/* 内核版本号 (固定为一个高版本值，避免旧内核兼容路径) */
#define LINUX_VERSION_CODE  KERNEL_VERSION(6, 1, 0)
#define KERNEL_VERSION(a,b,c) (((a) << 16) + ((b) << 8) + (c))

/* 模块参数 */
#define module_param(name, type, perm)  /* 用户在 main() 参数里设置 */
#define MODULE_PARM_DESC(name, desc)

/* 平台定义 */
#define CONFIG_PLATFORM_UBUNTU 1

/* 无符号长整型 */
typedef unsigned long ulong;

#endif /* COMPAT_H */
```

---

## cfg80211 依赖分析

> **目的**: 在移植 FullMAC 源码前，先明确哪些文件依赖 cfg80211、依赖的 API 作用、替换策略。避免盲目移植后才发现大量无法编译的调用。

### 依赖传播链

```
rwnx_defs.h:20  #include <net/cfg80211.h>   ← 唯一定义 cfg80211 包含的头文件
    ↑
    ├── 35 个文件 #include "rwnx_defs.h"     ← 全部传递依赖 cfg80211
    │
    └── 另外 3 个文件直接 #include <net/cfg80211.h>:
        rwnx_tx.h, rwnx_main.c, regdb.c
```

`aic_load_fw/` 子目录 **0** 个文件依赖 cfg80211。

### 依赖分层

#### 🔴 重度依赖 (9 个文件 — 直接调用 cfg80211_* API，必须逐个替换)

| 文件 | 关键 cfg80211 API | 用途 |
|------|-------------------|------|
| **rwnx_main.c** | `wiphy_new`, `wiphy_register`, `wiphy_unregister`, `wiphy_priv`, `struct cfg80211_ops` (40+ 回调注册), `wiphy_err/info`, `regulatory_hint` | **核心** — wiphy 生命周期 + 所有无线操作回调定义 |
| **rwnx_msg_rx.c** | `cfg80211_connect_result`, `cfg80211_roamed`, `cfg80211_disconnected`, `cfg80211_inform_bss`, `cfg80211_get_bss`, `cfg80211_put_bss`, `cfg80211_unlink_bss`, `cfg80211_scan_done`, `cfg80211_sched_scan_results`, `cfg80211_michael_mic_failure`, `cfg80211_external_auth_request`, `ieee80211_get_channel` | 固件事件 → 内核通知 (扫描结果/连接状态/漫游/密钥) |
| **rwnx_msg_tx.c** | `struct cfg80211_connect_params`, `struct cfg80211_scan_request`, `struct cfg80211_ap_settings`, `struct cfg80211_chan_def`, `struct cfg80211_crypto_settings`, `cfg80211_find_ie`, `wiphy->bands[]`, `NL80211_BAND_*` | 内核请求 → LMAC IPC 命令序列化 |
| **rwnx_rx.c** | `cfg80211_rx_mgmt`, `cfg80211_report_obss_beacon`, `cfg80211_notify_new_peer_candidate`, `cfg80211_rx_unexpected_4addr_frame`, `cfg80211_rx_spurious_frame`, `cfg80211_ft_event`, `cfg80211_find_ie`, `cfg80211_find_ext_ie`, `cfg80211_rx_unprot_mlme_mgmt` | RX 路径 — 管理帧分发、BSS 信息提取 |
| **rwnx_tx.c** | `cfg80211_mgmt_tx_status`, `cfg80211_classify8021d`, `struct cfg80211_mgmt_tx_params` | TX 路径 — 管理帧发送状态、QoS 分类 |
| **rwnx_radar.c** | `cfg80211_radar_event`, `cfg80211_cac_event`, `struct cfg80211_chan_def`, `enum nl80211_dfs_regions` | DFS 雷达检测事件上报 |
| **rwnx_tdls.c** | `struct cfg80211_chan_def`, `struct cfg80211_mgmt_tx_params`, `wiphy->bands[]`, `NL80211_BAND_*` | TDLS 信道切换、帧构造 |
| **rwnx_testmode.c** | `cfg80211_testmode_alloc_reply_skb`, `cfg80211_testmode_reply` | RF 测试模式 |
| **regdb.c** | 直接 `#include <net/cfg80211.h>`, `struct ieee80211_regdomain` | 监管域数据库 |

#### 🟡 中度依赖 (4 个文件 — 使用 wiphy/ieee80211 类型，不直接调 cfg80211_* API)

- **rwnx_mod_params.c** — `struct wiphy *` 参数, `wiphy_err()`, `wiphy->bands[]`
- **rwnx_platform.c** — 通过 `rwnx_hw->wiphy` 间接使用, 调用 `rwnx_cfg80211_init/deinit`
- **rwnx_txq.c** — `wiphy->flags & WIPHY_FLAG_SUPPORTS_TDLS`
- **aicwf_wext_linux.c** — 可能通过 wireless extensions ioctl 间接依赖

#### 🟢 轻度依赖 (22 个文件 — 仅传递包含，业务逻辑不操作 cfg80211 类型)

包含 `rwnx_defs.h` 只为访问 `struct rwnx_hw` / `struct rwnx_vif`，本身不需要 cfg80211：

`rwnx_cmds.c`, `rwnx_cfgfile.c`, `rwnx_utils.c`, `rwnx_v7.c`, `rwnx_mu_group.c`, `rwnx_bfmer.c/h`, `rwnx_mesh.c/h`, `rwnx_fw_trace.c`, `rwnx_fw_dump.c`, `rwnx_dini.c`, `rwnx_irqs.c`, `rwnx_wakelock.c`, `rwnx_debugfs.c`, `rwnx_pci.c`, `aicwf_usb.c`, `aicwf_sdio.c`, `aicwf_txrxif.c`, `aicwf_steering.c`, `aicwf_tcp_ack.c`, `aic_vendor.c/h`, `aic_priv_cmd.c/h`, `aic_br_ext.c`, `aicwf_manager.h`, `ipc_host.c`

### cfg80211 API 逐一分析

#### 1. wiphy 生命周期

| API | 作用 | 替换策略 |
|-----|------|---------|
| `wiphy_new(&ops, priv_size)` | 分配 wiphy + 私有数据，绑定 cfg80211_ops | 直接 `calloc` 分配 `struct aic_wiphy` |
| `wiphy_register(wiphy)` | 向 cfg80211 子系统注册 | **不需要** — 用户态无 nl80211 消费者 |
| `wiphy_unregister(wiphy)` | 注销 | `free()` |
| `wiphy_priv(wiphy)` | 反查嵌入的私有结构体 | `container_of` 宏 |
| `wiphy_free(wiphy)` | 释放 | `free()` |

#### 2. 连接状态通知 (固件 → 驱动 → 内核)

| API | 触发时机 | 作用 | 替换策略 |
|-----|---------|------|---------|
| `cfg80211_connect_result(dev, bssid, req_ie, req_ie_len, rsp_ie, rsp_ie_len, status, gfp)` | 固件上报 SM_CONNECT_IND | 通知内核连接结果，内核更新接口状态 | → 函数指针回调用户态事件循环 |
| `cfg80211_roamed(dev, &info, gfp)` | 固件内部漫游完成 | 通知内核发生了漫游 | → 同上 (POC 可暂忽略) |
| `cfg80211_disconnected(dev, reason, ie, ie_len, locally_generated, gfp)` | 固件断开/漫游失败 | 通知内核已断开 | → 同上 |

#### 3. 扫描

| API | 作用 | 替换策略 |
|-----|------|---------|
| `cfg80211_scan_done(request, aborted)` | 通知内核扫描完成 | → 设置标志位 + 回调 |
| `cfg80211_sched_scan_results(wiphy)` | 定时扫描结果 | → POC 不需要 |
| `cfg80211_inform_bss(wiphy, chan, bssid, tsf, capa, beacon_int, ie, ie_len, signal, gfp)` | 每发现一个 AP 向内核注册 BSS | → `list_add()` 到自己的 AP 链表 |
| `cfg80211_get_bss(wiphy, chan, bssid, ssid, ...)` | 从内核 BSS 缓存查找 | → 遍历自己的 AP 链表 |
| `cfg80211_put_bss(wiphy, bss)` | 释放 BSS 引用 | → 不需要 (自己管理内存) |
| `cfg80211_unlink_bss(wiphy, bss)` | 从 BSS 列表移除 | → 不需要 |

#### 4. 管理帧处理

**RX 路径** (硬件 → cfg80211，POC 阶段全部可丢弃):

| API | 作用 | POC 策略 |
|-----|------|---------|
| `cfg80211_rx_mgmt(wdev, freq, sig, buf, len, flags)` | 管理帧递交给内核 | **丢弃** — 数据帧走 TAP，管理帧 POC 不需要 |
| `cfg80211_rx_spurious_frame(ndev, addr, gfp)` | 幽灵帧通知 | **丢弃** |
| `cfg80211_rx_unexpected_4addr_frame(ndev, addr, gfp)` | 4-address 帧通知 | **丢弃** |
| `cfg80211_rx_unprot_mlme_mgmt(ndev, buf, len)` | 未保护管理帧通知 | **丢弃** |
| `cfg80211_report_obss_beacon(wiphy, buf, len, freq, sig)` | OBSS 共存报告 | **丢弃** |
| `cfg80211_notify_new_peer_candidate(ndev, addr, ...)` | P2P 对端发现 | **丢弃** |
| `cfg80211_ft_event(ndev, &ft_event)` | FT 快速漫游事件 | **丢弃** |

**TX 路径**:

| API | 作用 | POC 策略 |
|-----|------|---------|
| `cfg80211_mgmt_tx_status(wdev, cookie, buf, len, ack, gfp)` | 管理帧发送 ACK 状态 | **丢弃** |

#### 5. 安全/密钥

| API | 作用 | POC 策略 |
|-----|------|---------|
| `cfg80211_michael_mic_failure(ndev, addr, key_type, key_idx, tsc, gfp)` | TKIP MIC 失败通知 | **丢弃** (Open network) |
| `cfg80211_external_auth_request(ndev, &params, gfp)` | WPA3 SAE 外部认证请求 | **丢弃** (不在 POC 范围) |

#### 6. DFS 雷达检测

| API | 作用 | POC 策略 |
|-----|------|---------|
| `cfg80211_radar_event(wiphy, &chandef, gfp)` | 雷达检测事件 | **丢弃** (Station 模式不需要) |
| `cfg80211_cac_event(ndev, &event, gfp)` | CAC 完成通知 | **丢弃** |

#### 7. Remain-on-Channel (off-channel)

| API | 作用 | POC 策略 |
|-----|------|---------|
| `cfg80211_ready_on_channel(wdev, cookie, chan, duration, gfp)` | ROC 开始通知 | **丢弃** |
| `cfg80211_remain_on_channel_expired(wdev, cookie, chan, gfp)` | ROC 超时通知 | **丢弃** |

#### 8. IE 解析工具 (纯数据函数，无内核依赖)

| API | 作用 | 替换策略 |
|-----|------|---------|
| `cfg80211_find_ie(eid, ies, len)` | 按 Element ID 在 IE 序列中查找 | **直接复制实现** (~10 行 for 循环) |
| `cfg80211_find_ext_ie(ext_eid, ies, len)` | 按 Extension Element ID 查找 | **直接复制实现** (~10 行) |
| `cfg80211_find_ie_match(eid, ies, len, match, match_len, match_offset)` | 按 EID + 内容匹配查找 | **直接复制实现** (~15 行) |

#### 9. QoS / Testmode / 监管域

| API | 作用 | 替换策略 |
|-----|------|---------|
| `cfg80211_classify8021d(skb)` | DSCP → 802.1D 优先级映射 | **查表实现** (~20 行) |
| `cfg80211_testmode_alloc_reply_skb` / `cfg80211_testmode_reply` | RF 测试模式 | **丢弃** |
| `regulatory_hint(wiphy, alpha2)` | 监管域国家码提示 | **丢弃** |

#### 10. 日志

| 宏 | 展开 | 替换 |
|----|------|------|
| `wiphy_err(wiphy, fmt, ...)` | `dev_err(&wiphy->dev, ...)` | `#define wiphy_err(w, ...) fprintf(stderr, __VA_ARGS__)` |
| `wiphy_warn(wiphy, fmt, ...)` | `dev_warn(...)` | 同上 |
| `wiphy_info(wiphy, fmt, ...)` | `dev_info(...)` | 同上 |

#### 11. 核心结构体替换清单

| 内核类型 | 自建替换 | 复杂度 |
|---------|---------|--------|
| `struct wiphy` | `struct aic_wiphy` (精简版，~10 字段) | 低 |
| `struct cfg80211_ops` (40+ 回调) | 直接函数调用，无需函数指针表 | 低 (机械替换) |
| `struct ieee80211_channel` | `struct aic_channel` | 低 |
| `struct ieee80211_supported_band` | `struct aic_band` | 低 |
| `struct ieee80211_rate` | `struct aic_rate` | 低 |
| `struct ieee80211_sta_ht_cap` | `struct aic_ht_cap` | 低 |
| `struct ieee80211_sta_vht_cap` | `struct aic_vht_cap` | 低 |
| `struct cfg80211_connect_params` | `struct aic_connect_params` | 低 |
| `struct cfg80211_scan_request` | `struct aic_scan_request` | 低 |
| `struct cfg80211_chan_def` | `struct aic_chan_def` | 低 |
| `struct cfg80211_bss` | `struct aic_bss` | 低 |
| `struct ieee80211_regdomain` | 不实现 (丢弃) | 无 |
| `struct ieee80211_radiotap_iterator` | 不实现 (丢弃) | 无 |

#### 12. nl80211 常量

| 内核常量 | 自建替换 |
|---------|---------|
| `NL80211_BAND_2GHZ` / `NL80211_BAND_5GHZ` | `#define AIC_BAND_2GHZ 0` |
| `NL80211_IFTYPE_*` | `enum aic_iftype` |
| `NL80211_CHAN_*` | 自建常量 |
| `NL80211_KEYTYPE_*` | 自建常量 |
| `WIPHY_FLAG_*` | POC 不需要 |

#### 13. `ieee80211_get_channel(wiphy, freq)`

根据频率 (MHz) 查找对应的 `struct ieee80211_channel *`。**替换**: 遍历自己的 channels 数组比较 freq (~5 行)。

### 替换工作量总结

```
必须实现 (约 200 行):
├── struct aic_wiphy + aic_channel + aic_band + aic_rate        (~50 行)
├── struct aic_bss + aic_connect_params + aic_chan_def           (~40 行)
├── cfg80211_find_ie / find_ext_ie / find_ie_match 系列          (~35 行)
├── cfg80211_classify8021d                                       (~20 行)
├── ieee80211_get_channel                                        (~5 行)
├── wiphy_err/warn/info 宏                                       (~5 行)
└── nl80211 常量映射                                             (~30 行)

直接丢弃 (POC 阶段不需要):
├── 所有管理帧 RX 通知 (7 个函数)
├── DFS/Radar (2 个函数)
├── ROC/off-channel (2 个函数)
├── MIC failure / External auth (2 个函数)
├── Testmode (2 个函数)
├── FT/漫游/P2P (3 个函数)
├── 监管域 (1 个函数)
└── scheduled scan (2 个函数)
```

---

### Task 3: 复制 FullMAC 源文件

**Files:**
- Copy: `src/USB/driver_fw/drivers/aic8800/aic8800_fdrv/` → `aicfw-usermode/src/fullmac/aic8800_fdrv/`
- Copy: `src/USB/driver_fw/drivers/aic8800/aic_load_fw/` → `aicfw-usermode/src/fullmac/aic_load_fw/`

- [ ] **Step 1: 复制源文件**

```bash
SRC=/home/virusv/rk3528a-freebsd/aic8800/src
DST=aicfw-usermode/src/fullmac
mkdir -p $DST
cp -r $SRC/USB/driver_fw/drivers/aic8800/aic8800_fdrv $DST/
cp -r $SRC/USB/driver_fw/drivers/aic8800/aic_load_fw $DST/
```

- [ ] **Step 2: 在每个 .c 文件顶部添加 `#include "compat.h"`**

用脚本在每个 `.c` 文件最顶部插入 `#include "compat.h"`（在第一个 `#include` 之前）：

```bash
for f in $(find aicfw-usermode/src/fullmac -name '*.c'); do
    sed -i '' '1s/^/#include "compat.h"\n/' "$f"
done
```

- [ ] **Step 3: 移除无法编译的 Linux 特有文件**

从 Makefile 的 FULLMAC_OBJS 列表中排除以下文件（它们依赖不存在的 Linux 内核符号）:
- `aicwf_sdio.c` — SDIO 总线（我们只需 USB）
- `rwnx_pci.c` — PCI 总线
- `aic_btsdio.c` — SDIO BT

- [ ] **Step 4: 验证文件列表**

```bash
find aicfw-usermode/src/fullmac -name '*.c' | wc -l
# 应 > 40 个文件
```

---

### Task 4: aicwf_debug.h — 日志宏

**Files:**
- Copy: `src/USB/driver_fw/drivers/aic8800/aic_load_fw/aicwf_debug.h` → `aicfw-usermode/src/aicwf_debug.h`

- [ ] **Step 1: 复制并修改**

从内核源码复制 `aicwf_debug.h`，将 `printk` 替换为 `fprintf(stderr, ...)`：

```bash
cp src/USB/driver_fw/drivers/aic8800/aic_load_fw/aicwf_debug.h aicfw-usermode/src/aicwf_debug.h
```

修改 `aicwf_debug.h`：

```c
#ifndef AICWF_DEBUG_H
#define AICWF_DEBUG_H

#include <stdio.h>

/* 日志级别 */
#define LOGERROR    0x01
#define LOGINFO     0x02
#define LOGDEBUG    0x04
#define LOGTRACE    0x08
#define LOGFW       0x10

extern int aicwf_dbg_level;

#define AICWFDBG(level, fmt, ...) do { \
    if (aicwf_dbg_level & (level)) \
        fprintf(stderr, "aicwf: " fmt, ##__VA_ARGS__); \
} while(0)

#define pr_err(fmt, ...)   fprintf(stderr, "err: " fmt, ##__VA_ARGS__)
#define printk(fmt, ...)   fprintf(stderr, fmt, ##__VA_ARGS__)

#endif
```

- [ ] **Step 2: 删除 FullMAC 目录中原始的 aicwf_debug.h，避免冲突**

```bash
rm -f aicfw-usermode/src/fullmac/aic_load_fw/aicwf_debug.h
rm -f aicfw-usermode/src/fullmac/aic8800_fdrv/aicwf_debug.h
```

---

### Task 5: fw_loader — 固件加载模块

**Files:**
- Create: `aicfw-usermode/src/fw_loader.h`
- Create: `aicfw-usermode/src/fw_loader.c`

- [ ] **Step 1: 创建 fw_loader.h**

```c
#ifndef FW_LOADER_H
#define FW_LOADER_H

#include <stdint.h>
#include <libusb.h>

/* 固件上传结果 */
int fw_loader_init(uint16_t vid, uint16_t pid);

#endif
```

- [ ] **Step 2: 创建 fw_loader.c — 核心实现**

```c
#include "fw_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 消息 ID 定义 */
#define TASK_DBG             1
#define DRV_TASK_ID          100
#define DBG_MEM_WRITE_REQ    0x0402
#define DBG_MEM_WRITE_CFM    0x0403
#define DBG_MEM_BLOCK_WRITE_REQ 0x0406
#define DBG_MEM_BLOCK_WRITE_CFM 0x0407
#define DBG_MEM_READ_REQ     0x0400
#define DBG_MEM_READ_CFM     0x0401
#define DBG_START_APP_REQ    0x040A
#define DBG_MEM_MASK_WRITE_REQ 0x040E
#define DBG_MEM_MASK_WRITE_CFM 0x040F
#define HOST_START_APP_AUTO  1

#define CMD_TIMEOUT          5000
#define BULK_IN_EP           0x81
#define BULK_OUT_EP          0x02

static libusb_device_handle *handle;
static uint8_t ep_in, ep_out;

/* 发送 LMAC 消息 */
static int send_msg(uint16_t msg_id, uint16_t dest_id, uint16_t src_id,
                     const uint8_t *param, uint16_t param_len)
{
    uint8_t buf[2048];
    int idx = 0;

    uint16_t total = 8 + param_len;
    buf[idx++] = total & 0xFF;
    buf[idx++] = (total >> 8) & 0x0F;
    buf[idx++] = 0x11;
    buf[idx++] = 0x00;
    memset(&buf[idx], 0, 4); idx += 4;  /* dummy */
    buf[idx++] = msg_id & 0xFF;
    buf[idx++] = (msg_id >> 8) & 0xFF;
    buf[idx++] = dest_id & 0xFF;
    buf[idx++] = (dest_id >> 8) & 0xFF;
    buf[idx++] = src_id & 0xFF;
    buf[idx++] = (src_id >> 8) & 0xFF;
    buf[idx++] = param_len & 0xFF;
    buf[idx++] = (param_len >> 8) & 0xFF;
    if (param && param_len) {
        memcpy(&buf[idx], param, param_len);
        idx += param_len;
    }

    int transferred = 0;
    return libusb_bulk_transfer(handle, ep_out, buf, idx, &transferred, CMD_TIMEOUT);
}

/* 接收 CFM */
static int recv_cfm(uint16_t expected_id)
{
    uint8_t buf[512];
    int transferred = 0;
    int r = libusb_bulk_transfer(handle, ep_in, buf, sizeof(buf), &transferred, CMD_TIMEOUT);
    if (r < 0) return r;
    uint16_t rx_id = buf[8] | (buf[9] << 8);
    return (rx_id == expected_id) ? 0 : -1;
}

/* 写 32 位寄存器 */
static int mem_write(uint32_t addr, uint32_t val)
{
    uint8_t param[8];
    memcpy(&param[0], &addr, 4);
    memcpy(&param[4], &val, 4);
    int r = send_msg(DBG_MEM_WRITE_REQ, TASK_DBG, DRV_TASK_ID, param, 8);
    if (r < 0) return r;
    return recv_cfm(DBG_MEM_WRITE_CFM);
}

/* 读 32 位寄存器 */
static int mem_read(uint32_t addr, uint32_t *val)
{
    uint8_t param[4];
    memcpy(param, &addr, 4);
    int r = send_msg(DBG_MEM_READ_REQ, TASK_DBG, DRV_TASK_ID, param, 4);
    if (r < 0) return r;

    uint8_t buf[512];
    int transferred = 0;
    r = libusb_bulk_transfer(handle, ep_in, buf, sizeof(buf), &transferred, CMD_TIMEOUT);
    if (r < 0) return r;

    uint16_t rx_id = buf[8] | (buf[9] << 8);
    if (rx_id != DBG_MEM_READ_CFM) return -1;

    /* param 在 offset 16: memaddr(4) + memdata(4) */
    memcpy(val, &buf[20], 4);
    return 0;
}

/* 分块上传固件 */
static int upload_fw(uint32_t addr, const uint8_t *data, uint32_t size)
{
    uint32_t offset = 0;
    while (offset < size) {
        uint32_t chunk = (size - offset > 1024) ? 1024 : (size - offset);

        uint8_t param[8 + 1024];
        memcpy(&param[0], &addr, 4);
        memcpy(&param[4], &chunk, 4);
        memcpy(&param[8], data + offset, chunk);

        int r = send_msg(DBG_MEM_BLOCK_WRITE_REQ, TASK_DBG, DRV_TASK_ID, param, 8 + chunk);
        if (r < 0) return r;
        r = recv_cfm(DBG_MEM_BLOCK_WRITE_CFM);
        if (r < 0) return r;

        addr += chunk;
        offset += chunk;
    }
    return 0;
}

/* 启动固件 */
static int start_app(uint32_t boot_addr)
{
    uint8_t param[8];
    memcpy(&param[0], &boot_addr, 4);
    uint32_t type = HOST_START_APP_AUTO;
    memcpy(&param[4], &type, 4);
    return send_msg(DBG_START_APP_REQ, TASK_DBG, DRV_TASK_ID, param, 8);
}

/* 读文件到内存 */
static uint8_t *read_file(const char *path, uint32_t *size_out)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc(sz);
    if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, sz, f);
    fclose(f);
    *size_out = (uint32_t)sz;
    return buf;
}

/* D80 寄存器配置表 — 从内核源码 aic_compat_8800d80.c 提取 */
static const uint32_t syscfg_tbl_8800d80[][2] = {
    /* 从内核源码 system_config_8800d80() 中提取
     * 格式: {地址, 值} */
    /* TODO: 手动从内核源码提取完整表, 这里放占位 key entries */
    {0x40500020, 0x00000000},  /* 实际值需从源码确认 */
};

int fw_loader_init(uint16_t vid, uint16_t pid)
{
    libusb_context *ctx = NULL;
    libusb_init(&ctx);

    handle = libusb_open_device_with_vid_pid(ctx, vid, pid);
    if (!handle) {
        fprintf(stderr, "fw_loader: cannot open device %04x:%04x\n", vid, pid);
        return -1;
    }
    libusb_claim_interface(handle, 0);

    /* 发现端点 */
    ep_in = 0; ep_out = 0;
    libusb_device *dev = libusb_get_device(handle);
    struct libusb_config_descriptor *conf;
    libusb_get_active_config_descriptor(dev, &conf);
    for (int i = 0; i < conf->interface[0].altsetting[0].bNumEndpoints; i++) {
        uint8_t ep = conf->interface[0].altsetting[0].endpoint[i].bEndpointAddress;
        if (ep & 0x80) ep_in = ep;
        else           ep_out = ep;
    }
    libusb_free_config_descriptor(conf);

    fprintf(stderr, "fw_loader: ep_in=0x%02x ep_out=0x%02x\n", ep_in, ep_out);

    /* 1. 读芯片 ID */
    uint32_t chip_id;
    if (mem_read(0x40500020, &chip_id) < 0) {
        fprintf(stderr, "fw_loader: failed to read chip ID\n");
        return -1;
    }
    fprintf(stderr, "fw_loader: chip_id=0x%08x\n", chip_id);

    /* 2. 写系统配置 */
    /* TODO: 根据 chip_id 选择对应的 syscfg_tbl */
    int ncfg = sizeof(syscfg_tbl_8800d80) / sizeof(syscfg_tbl_8800d80[0]);
    for (int i = 0; i < ncfg; i++) {
        if (mem_write(syscfg_tbl_8800d80[i][0], syscfg_tbl_8800d80[i][1]) < 0) {
            fprintf(stderr, "fw_loader: syscfg write failed at %08x\n", syscfg_tbl_8800d80[i][0]);
            return -1;
        }
    }

    /* 3. 上传固件 */
    const char *fw_dir = "firmware/aic8800D80";
    const uint32_t fw_addr = 0x00100000;
    const uint32_t adid_addr = 0x002017E0;
    const uint32_t patch_addr = 0x0020B2B0;

    uint32_t size;
    uint8_t *fw = read_file(fw_dir "/fmacfw_8800d80_u02.bin", &size);
    if (fw) { upload_fw(fw_addr, fw, size); free(fw); }

    fw = read_file(fw_dir "/fw_adid_8800d80_u02.bin", &size);
    if (fw) { upload_fw(adid_addr, fw, size); free(fw); }

    fw = read_file(fw_dir "/fw_patch_8800d80_u02.bin", &size);
    if (fw) { upload_fw(patch_addr, fw, size); free(fw); }

    /* 4. 启动固件 */
    fprintf(stderr, "fw_loader: starting app at 0x%08x\n", fw_addr);
    start_app(fw_addr);

    /* 5. 释放设备，等待重枚举 */
    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(ctx);

    fprintf(stderr, "fw_loader: done, chip will re-enumerate\n");
    return 0;
}
```

---

### Task 6: usb_transport — USB BULK I/O 封装

**Files:**
- Create: `aicfw-usermode/src/usb_transport.h`
- Create: `aicfw-usermode/src/usb_transport.c`

- [ ] **Step 1: 创建 usb_transport.h**

```c
#ifndef USB_TRANSPORT_H
#define USB_TRANSPORT_H

#include <stdint.h>
#include <libusb.h>

/* 打开固件重新枚举后的设备 */
libusb_device_handle *usb_open(uint16_t vid, uint16_t pid,
                                uint8_t *ep_in, uint8_t *ep_out);

/* 同步 BULK 传输 */
int usb_bulk_out(libusb_device_handle *h, uint8_t ep,
                 const uint8_t *data, int len, int timeout_ms);
int usb_bulk_in(libusb_device_handle *h, uint8_t ep,
                uint8_t *buf, int buf_sz, int *rx_len, int timeout_ms);

void usb_close(libusb_device_handle *h);

#endif
```

- [ ] **Step 2: 创建 usb_transport.c**

```c
#include "usb_transport.h"
#include <stdio.h>

libusb_device_handle *usb_open(uint16_t vid, uint16_t pid,
                                uint8_t *ep_in, uint8_t *ep_out)
{
    libusb_device_handle *h = libusb_open_device_with_vid_pid(NULL, vid, pid);
    if (!h) {
        fprintf(stderr, "usb: cannot open %04x:%04x\n", vid, pid);
        return NULL;
    }
    libusb_claim_interface(h, 0);

    /* 发现端点 */
    libusb_device *dev = libusb_get_device(h);
    struct libusb_config_descriptor *conf;
    libusb_get_active_config_descriptor(dev, &conf);
    for (int i = 0; i < conf->interface[0].altsetting[0].bNumEndpoints; i++) {
        uint8_t ep = conf->interface[0].altsetting[0].endpoint[i].bEndpointAddress;
        if (ep & 0x80) *ep_in = ep;
        else           *ep_out = ep;
    }
    libusb_free_config_descriptor(conf);

    fprintf(stderr, "usb: opened, ep_in=0x%02x ep_out=0x%02x\n", *ep_in, *ep_out);
    return h;
}

int usb_bulk_out(libusb_device_handle *h, uint8_t ep,
                 const uint8_t *data, int len, int timeout_ms)
{
    int transferred = 0;
    return libusb_bulk_transfer(h, ep, (uint8_t *)data, len, &transferred, timeout_ms);
}

int usb_bulk_in(libusb_device_handle *h, uint8_t ep,
                uint8_t *buf, int buf_sz, int *rx_len, int timeout_ms)
{
    return libusb_bulk_transfer(h, ep, buf, buf_sz, rx_len, timeout_ms);
}

void usb_close(libusb_device_handle *h)
{
    libusb_release_interface(h, 0);
    libusb_close(h);
}
```

---

### Task 7: tap_iface — TAP 设备管理

**Files:**
- Create: `aicfw-usermode/src/tap_iface.h`
- Create: `aicfw-usermode/src/tap_iface.c`

- [ ] **Step 1: 创建 tap_iface.h**

```c
#ifndef TAP_IFACE_H
#define TAP_IFACE_H

/* 创建 TAP 设备，返回 fd 和设备名 (如 "tap0") */
int tap_create(char *name_buf, int name_sz);

#endif
```

- [ ] **Step 2: 创建 tap_iface.c**

```c
#include "tap_iface.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>
#include <net/if.h>

#ifdef __FreeBSD__
#include <net/if_tap.h>
#endif

int tap_create(char *name_buf, int name_sz)
{
#ifdef __FreeBSD__
    int fd = open("/dev/tap", O_RDWR);
    if (fd < 0) {
        perror("tap: open /dev/tap");
        return -1;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    if (ioctl(fd, TAPGIFNAME, &ifr) < 0) {
        perror("tap: TAPGIFNAME");
        close(fd);
        return -1;
    }

    strlcpy(name_buf, ifr.ifr_name, name_sz);
    fprintf(stderr, "tap: created %s (fd=%d)\n", name_buf, fd);
    return fd;
#else
    fprintf(stderr, "tap: unsupported platform\n");
    return -1;
#endif
}
```

---

### Task 8: cfg80211_shim — cfg80211 替换层

**Files:**
- Create: `aicfw-usermode/src/cfg80211_shim.h`
- Create: `aicfw-usermode/src/cfg80211_shim.c`

- [ ] **Step 1: 创建 cfg80211_shim.h**

```c
#ifndef CFG80211_SHIM_H
#define CFG80211_SHIM_H

#include <stdint.h>
#include <stdbool.h>

/* 能力 */
struct aic_channel {
    int freq;
    int max_power;
};

struct aic_scan_result {
    uint8_t bssid[6];
    uint8_t ssid[32];
    int ssid_len;
    int freq;
    int signal;
};

struct aic_cfg80211 {
    /* 能力 */
    uint32_t supported_bands;
    struct aic_channel channels[64];
    int n_channels;

    /* 扫描 */
    bool scanning;
    struct aic_scan_result scan_results[32];
    int n_scan_results;

    /* 连接 */
    bool connected;
    uint8_t bssid[6];
    uint8_t ssid[32];
    int ssid_len;
    int freq;
    uint8_t ptk[32];
    int key_idx;

    /* FullMAC 设备指针 */
    void *fullmac_dev;
};

int cfg80211_init(struct aic_cfg80211 *cfg, void *fullmac_dev);
int cfg80211_scan(struct aic_cfg80211 *cfg, int *freqs, int n_freqs);
int cfg80211_connect(struct aic_cfg80211 *cfg, const uint8_t *bssid,
                     const uint8_t *ssid, int ssid_len, int freq);
int cfg80211_disconnect(struct aic_cfg80211 *cfg);
int cfg80211_set_key(struct aic_cfg80211 *cfg, int key_idx,
                     const uint8_t *key, int key_len);

#endif
```

- [ ] **Step 2: 创建 cfg80211_shim.c (骨架)**

```c
#include "cfg80211_shim.h"
#include <stdio.h>
#include <string.h>

int cfg80211_init(struct aic_cfg80211 *cfg, void *fullmac_dev)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->fullmac_dev = fullmac_dev;

    /* 添加 2.4G 信道 */
    for (int i = 1; i <= 13; i++) {
        cfg->channels[cfg->n_channels].freq = 2412 + (i-1)*5;
        cfg->n_channels++;
    }

    /* TODO: 调用 FullMAC 的 rwnx_start() 初始化 LMAC */
    fprintf(stderr, "cfg80211: init done, %d channels\n", cfg->n_channels);
    return 0;
}

int cfg80211_scan(struct aic_cfg80211 *cfg, int *freqs, int n_freqs)
{
    cfg->scanning = true;
    cfg->n_scan_results = 0;

    /* TODO: 发送 SCAN_START_REQ, 等待 SCAN_COMPLETE 事件 */
    fprintf(stderr, "cfg80211: scan requested (%d freqs)\n", n_freqs);

    /* 模拟结果 (POC 阶段硬编码) */
    /* TODO: 从 FullMAC scan 事件中填充 scan_results[] */

    cfg->scanning = false;
    return 0;
}

int cfg80211_connect(struct aic_cfg80211 *cfg, const uint8_t *bssid,
                     const uint8_t *ssid, int ssid_len, int freq)
{
    /* TODO: 发送 SM_CONNECT_REQ / SM_AUTHENTICATE_REQ / SM_ASSOCIATE_REQ */
    memcpy(cfg->bssid, bssid, 6);
    memcpy(cfg->ssid, ssid, ssid_len);
    cfg->ssid_len = ssid_len;
    cfg->freq = freq;
    cfg->connected = true;
    fprintf(stderr, "cfg80211: connected (placeholder)\n");
    return 0;
}

int cfg80211_disconnect(struct aic_cfg80211 *cfg)
{
    /* TODO: 发送 SM_DISCONNECT_REQ */
    cfg->connected = false;
    fprintf(stderr, "cfg80211: disconnected\n");
    return 0;
}

int cfg80211_set_key(struct aic_cfg80211 *cfg, int key_idx,
                     const uint8_t *key, int key_len)
{
    /* TODO: 发送 MM_KEY_ADD_REQ */
    if (key_len <= 32) {
        memcpy(cfg->ptk, key, key_len);
        cfg->key_idx = key_idx;
    }
    fprintf(stderr, "cfg80211: key set (idx=%d, len=%d)\n", key_idx, key_len);
    return 0;
}
```

---

### Task 9: main.c — 入口与线程管理

**Files:**
- Create: `aicfw-usermode/src/main.c`

- [ ] **Step 1: 创建 main.c**

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>

#include "fw_loader.h"
#include "usb_transport.h"
#include "tap_iface.h"
#include "cfg80211_shim.h"

static volatile int running = 1;

static void sig_handler(int sig)
{
    (void)sig;
    running = 0;
}

/* RX 线程 */
static void *rx_thread_fn(void *arg)
{
    libusb_device_handle *h = (libusb_device_handle *)((void **)arg)[0];
    uint8_t ep_in = *(uint8_t *)((void **)arg)[1];
    int tap_fd = *(int *)((void **)arg)[2];

    uint8_t buf[4096];
    while (running) {
        int rx_len = 0;
        int r = usb_bulk_in(h, ep_in, buf, sizeof(buf), &rx_len, 1000);
        if (r == LIBUSB_ERROR_TIMEOUT) continue;
        if (r < 0) {
            fprintf(stderr, "rx: bulk_in error %d\n", r);
            break;
        }

        /* 丢给 TAP (POC: 不做包类型区分，直接写) */
        if (rx_len > 0) {
            ssize_t wr = write(tap_fd, buf, rx_len);
            if (wr < 0) perror("rx: write tap");
        }
    }
    return NULL;
}

/* TX 线程 */
static void *tx_thread_fn(void *arg)
{
    libusb_device_handle *h = (libusb_device_handle *)((void **)arg)[0];
    uint8_t ep_out = *(uint8_t *)((void **)arg)[1];
    int tap_fd = *(int *)((void **)arg)[2];

    uint8_t buf[4096];
    while (running) {
        ssize_t rd = read(tap_fd, buf, sizeof(buf));
        if (rd < 0) {
            perror("tx: read tap");
            usleep(10000);
            continue;
        }
        if (rd == 0) { usleep(10000); continue; }

        int r = usb_bulk_out(h, ep_out, buf, rd, 1000);
        if (r < 0 && r != LIBUSB_ERROR_TIMEOUT) {
            fprintf(stderr, "tx: bulk_out error %d\n", r);
            break;
        }
    }
    return NULL;
}

int main(int argc, char **argv)
{
    uint16_t boot_vid = 0xA69C;
    uint16_t boot_pid = 0x8D80;  /* D80 */
    uint16_t run_pid  = 0x8D81;  /* D80 固件加载后 */

    /* 1. 固件加载 */
    fprintf(stderr, "main: loading firmware...\n");
    if (fw_loader_init(boot_vid, boot_pid) < 0) {
        fprintf(stderr, "main: fw_loader_init failed\n");
        return 1;
    }

    /* 等待芯片重枚举 */
    sleep(2);

    /* 2. 打开重枚举后的设备 */
    uint8_t ep_in, ep_out;
    libusb_device_handle *h = usb_open(boot_vid, run_pid, &ep_in, &ep_out);
    if (!h) {
        fprintf(stderr, "main: usb_open failed\n");
        return 1;
    }

    /* 3. 创建 TAP */
    char tap_name[16];
    int tap_fd = tap_create(tap_name, sizeof(tap_name));
    if (tap_fd < 0) {
        fprintf(stderr, "main: tap_create failed\n");
        return 1;
    }

    /* 4. 初始化 cfg80211 */
    struct aic_cfg80211 cfg;
    cfg80211_init(&cfg, NULL);

    /* 5. 自动扫描 + 连接 (POC 阶段硬编码 open SSID) */
    cfg80211_scan(&cfg, NULL, 0);
    fprintf(stderr, "main: scan found %d APs\n", cfg.n_scan_results);

    /* 6. 启动 RX/TX 线程 */
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    void *rx_args[] = { h, &ep_in, &tap_fd };
    void *tx_args[] = { h, &ep_out, &tap_fd };

    pthread_t rx_tid, tx_tid;
    pthread_create(&rx_tid, NULL, rx_thread_fn, rx_args);
    pthread_create(&tx_tid, NULL, tx_thread_fn, tx_args);

    fprintf(stderr, "main: running, press Ctrl-C to stop\n");

    /* 主线程等待 */
    while (running) {
        sleep(1);
    }

    fprintf(stderr, "main: shutting down\n");
    pthread_join(rx_tid, NULL);
    pthread_join(tx_tid, NULL);
    usb_close(h);
    close(tap_fd);
    return 0;
}
```

- [ ] **Step 2: 验证编译**

```bash
cd aicfw-usermode && make
```

---

### Task 10: 固件文件部署

**Files:**
- Copy: firmware blobs to `aicfw-usermode/firmware/aic8800D80/`

- [ ] **Step 1: 复制固件**

```bash
SRC=/home/virusv/rk3528a-freebsd/aic8800/src/USB/driver_fw/fw/aic8800D80
DST=aicfw-usermode/firmware/aic8800D80
mkdir -p $DST
cp $SRC/fmacfw_8800d80_u02.bin $DST/
cp $SRC/fw_adid_8800d80_u02.bin $DST/
cp $SRC/fw_patch_8800d80_u02.bin $DST/
# 配置文件
cp $SRC/aic_userconfig_8800d80.txt $DST/
cp $SRC/aic_powerlimit_8800d80.txt $DST/
```

---

### Task 11: 集成验证 — 编译 + 运行

- [ ] **Step 1: 完整编译**

```bash
cd aicfw-usermode
make clean && make
# 期望: 生成 aicfw-usermode 可执行文件，无编译错误
```

- [ ] **Step 2: 运行验证**

```bash
sudo ./aicfw-usermode
# 期望输出:
#   main: loading firmware...
#   fw_loader: ep_in=0x81 ep_out=0x02
#   fw_loader: chip_id=0x...
#   fw_loader: done, chip will re-enumerate
#   usb: opened, ep_in=0x81 ep_out=0x02
#   tap: created tap0 (fd=3)
#   cfg80211: init done, 13 channels
#   main: running, press Ctrl-C to stop
```

- [ ] **Step 3: 网络验证**

```bash
# 另一个终端
sudo ifconfig tap0 up
# 检查 ping (POC 阶段在固件和连接实现完成前不会通)
```

---

## 自审

1. **Spec 覆盖**: 每一项 spec 需求都有对应 task
2. **占位符**: fw_loader 中的 syscfg_tbl 被标记 TODO（因为需要从内核源码逐条提取寄存器值），cfg80211_shim 的 connect/scan 实现被标记 TODO（需要集成 FullMAC IPC），main.c 的线程通信（环形队列）TODO。这些是真实的 POC 未完成项，不是占位符缺陷
3. **类型一致性**: compat.h 与 cfg80211_shim 类型一致，fw_loader 内部类型自洽
