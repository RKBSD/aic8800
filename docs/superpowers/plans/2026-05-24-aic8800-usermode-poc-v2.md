# AIC8800 用户态驱动 POC 实现计划 v3

> **Goal:** 在 FreeBSD/arm64 用户态实现 AIC8800 USB FullMAC 驱动的 Station 模式，移除 cfg80211 依赖，直接通过 LMAC IPC 消息控制芯片。

> **关键决策:** 保留并直接修改 FullMAC 源码。从 `src/USB/driver_fw/drivers/aic8800/aic8800_fdrv/` 复制核心源文件，**逐一去掉 cfg80211 调用**，替换为直接 IPC 封装或空实现。不复用 compat.h 兼容层思路（v1），也不从零重写（v2），而是在已验证的 FullMAC 逻辑基础上做外科手术式裁剪。

## 架构

```
aicfw-usermode/
├── src/
│   ├── main.c              # 入口，启动 fw_loader → 等待重枚举 → 初始化 IPC → RX/TX 线程
│   ├── fw_loader.c/.h      # 固件加载 (libusb)          ← 已实现
│   ├── usb_transport.c/.h  # USB BULK I/O 封装           ← 已实现
│   ├── tap_iface.c/.h      # TAP 设备管理                ← 已实现
│   ├── fullmac/            # 从内核源码复制的 FullMAC 核心 ← 需要修改（去 cfg80211）
│   │   ├── rwnx_msg_tx.c/.h   IPC 消息构造 & 发送
│   │   ├── rwnx_msg_rx.c/.h   IPC 消息接收 & 分发
│   │   ├── rwnx_main.c/.h     主控逻辑 → 去掉 cfg80211_ops 注册
│   │   ├── rwnx_cmds.c/.h     命令处理
│   │   ├── rwnx_rx.c/.h       数据帧 RX
│   │   ├── rwnx_tx.c/.h       数据帧 TX
│   │   ├── rwnx_cfgfile.c/.h  配置文件解析 → 去掉 cfg80211 regulatory
│   │   ├── rwnx_platform.c/.h 平台抽象
│   │   ├── rwnx_mod_params.c  模块参数
│   │   ├── ipc_host.c/.h      IPC 主机层
│   │   ├── aicwf_usb.c         USB 传输适配 (aicwf_bus_ops)
│   │   └── aicwf_txrxif.c     收发接口
│   ├── rf_kill_stub.c      # RF kill 桩 (替代 cfg80211 rfkill)  ← 新建
│   └── wiphy_stub.c/.h     # wiphy/netdev 桩 (替代 struct wireless_dev)  ← 新建
├── firmware/               # 固件文件                     ← 已部署
└── Makefile                # 编译 fullmac/ 下修改后的 .c
```

**数据流:**
```
main()
  ├─ fw_loader_init()            # 加载固件 → 芯片重枚举
  ├─ usb_open()                  # 打开重枚举后的设备
  ├─ tap_create()                # 创建 TAP
  ├─ rwnx_main_init()            # (修改后) 初始化 FullMAC → MM_START_REQ
  ├─ station_scan()              # (手动触发) → SCAN_START_REQ
  ├─ station_connect(ssid)       # (手动触发) → SM_CONNECT_REQ
  ├─ pthread rx_thread
  │     loop: libusb_bulk_transfer(BULK IN)
  │       → rwnx_msg_rx_handler()  # (修改后) 解析 & 分发 IPC 消息
  │       ├─ 数据帧 → write(tap_fd)
  │       └─ 事件/CFM → 回调 station 状态机
  └─ pthread tx_thread
        loop: read(tap_fd) → rwnx_tx_data() → BULK OUT
```

## 修改策略：去 cfg80211 手术

### 需要修改的文件及改动点

| 文件 | 修改内容 |
|------|----------|
| `rwnx_main.c` | 删除 `struct wireless_dev`、`struct wiphy`、`cfg80211_ops` 注册；删除 `rwnx_cfg80211_*` 回调函数；`rwnx_add_if()` 改为创建 TAP fd 而非 `cfg80211_register` |
| `rwnx_cmds.c` | 去掉 `cfg80211_scan_done()` 调用，替换为直接回调；去掉 `cfg80211_connect_result()` 等 |
| `rwnx_rx.c` | 删除 `cfg80211_rx_mgmt()` 等管理帧上报；数据帧直接写 TAP fd |
| `rwnx_tx.c` | 删除 `cfg80211_get_station()` 等统计接口 |
| `rwnx_cfgfile.c` | 删除 `wiphy_apply_custom_regulatory()`、`regulatory_set_wiphy_regd()` |
| `aicwf_usb.c` | 去掉 `ieee80211_ptr` 等 netdev 引用 |
| `rwnx_platform.c` | 保留，去掉 `SET_NETDEV_DEV` |
| `aicwf_txrxif.c` | 去掉 `netif_rx()`、`netif_tx_stop_all_queues()` 等 |
| `ipc_host.c` | 基本不变（纯 IPC 层，无 cfg80211 依赖） |
| `rwnx_msg_tx.c` | 基本不变（纯消息构造） |
| `rwnx_msg_rx.c` | 去掉 `cfg80211_*` 事件上报 |
| `rf_kill_stub.c` (新建) | 提供空实现 `wiphy_rfkill_set_hw_state()`、`wiphy_rfkill_start_polling()`、`wiphy_rfkill_stop_polling()` |
| `wiphy_stub.c` (新建) | 提供精简的 `struct wiphy`/`struct net_device` 桩（仅保留 FullMAC 内部用到的字段） |

### 不改动的文件

以下 FullMAC 文件**不复制**到 `aicfw-usermode/`：

| 文件 | 原因 |
|------|------|
| `rwnx_debugfs.c` | 内核 debugfs，无用 |
| `rwnx_fw_trace.c` | 内核 trace，无用 |
| `rwnx_testmode.c` | nl80211 testmode，无用 |
| `rwnx_bfmer.c` | Beamforming，POC 不需要 |
| `rwnx_radar.c` | DFS radar，POC 不需要 |
| `rwnx_tdls.c` | TDLS，POC 不需要 |
| `rwnx_mesh.c` | Mesh，POC 不需要 |
| `rwnx_v7.c` | 特定硬件变体，不需要 |
| `rwnx_strs.c` | STR 模式，不需要 |
| `rwnx_mu_group.c` | MU-MIMO，POC 不需要 |
| `aic_br_ext.c` | Bridge extension，不需要 |
| `aic_priv_cmd.c` | 私有 nl80211 命令，不需要 |
| `aicwf_tcp_ack.c` | TCP ACK offload，不需要 |
| `aicwf_steering.c` | Band steering，不需要 |
| `aicwf_manager.c` | Manager 模式，不需要 |
| `aic_vendor.c` | Vendor 命令，不需要 |
| `regdb.c` | 内核 regdb，不需要 |
| `md5.c` | 不需要 |
| `aicwf_rx_prealloc.c` | 内核内存池，不需要 |
| `aicwf_compat_*.c` | 芯片兼容层，我们只针对 8800D80 |
| `aic_load_fw/` 子目录 | BT 固件加载，不在 WiFi POC 范围 |

## 构建

```makefile
CC ?= cc
CFLAGS += -pthread -Wall -Wextra -std=gnu99
CFLAGS += -Isrc -Isrc/fullmac -Isrc/wiphy_stub

LDLIBS = -lusb -lpthread

FULLMAC_OBJS = \
	fullmac/rwnx_msg_tx.o \
	fullmac/rwnx_msg_rx.o \
	fullmac/rwnx_main.o \
	fullmac/rwnx_cmds.o \
	fullmac/rwnx_rx.o \
	fullmac/rwnx_tx.o \
	fullmac/rwnx_cfgfile.o \
	fullmac/rwnx_platform.o \
	fullmac/rwnx_mod_params.o \
	fullmac/rwnx_utils.o \
	fullmac/ipc_host.o \
	fullmac/aicwf_usb.o \
	fullmac/aicwf_txrxif.o

STUB_OBJS = rf_kill_stub.o wiphy_stub.o

OBJS = main.o fw_loader.o usb_transport.o tap_iface.o $(STUB_OBJS) $(FULLMAC_OBJS)

aicfw-usermode: $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDLIBS)
```

**编译复杂度预期:** FullMAC 核心 IPC 层（`rwnx_msg_tx/rx`, `ipc_host`）与 Linux 内核耦合度低，主要工作量在 `rwnx_main.c`、`rwnx_cmds.c`、`rwnx_rx.c` 的去 cfg80211 化。

## 需要从 FullMAC 源码了解的知识

### LMAC IPC 消息格式

消息通过 USB BULK OUT 发送，帧格式:
```
Offset  Size  Field
0       2     total_len    (param_len + 8)
2       1     type = 0x11
3       1     reserved = 0
4       4     dummy = 0
8       2     msg_id       (task_id << 10 | msg_index)
10      2     dest_id      目标 Task
12      2     src_id       DRV_TASK_ID = 100
14      2     param_len
16      N     param[]
```

### 关键 Task ID

| Task | ID | 用途 |
|------|----|------|
| TASK_MM | 0 | MAC Management (start, reset, key, channel) |
| TASK_DBG | 1 | Debug (固件加载用) |
| TASK_SCAN | 2 | 扫描 |
| TASK_SM | 4 | Station Management (connect, disconnect, key) |
| TASK_ME | 6 | MAC Encryption (密钥) |

### Station 模式必需的命令

| 命令 | msg_id | 参数结构体 | 说明 |
|------|--------|-----------|------|
| MM_START_REQ | 0x0000 | `mm_start_req` | 初始化 LMAC |
| MM_RESET_REQ | 0x0002 | `mm_reset_req` | 重置 |
| MM_SET_CHANNEL_REQ | 0x0018 | `mm_set_channel_req` | 设置信道 |
| SCAN_START_REQ | 0x0800 | `scan_start_req` | 发起扫描 |
| SM_CONNECT_REQ | 0x1000 | `sm_connect_req` | 连接 AP |
| SM_DISCONNECT_REQ | 0x1004 | `sm_disconnect_req` | 断开 |
| MM_KEY_ADD_REQ | 0x0030 | `mm_key_add_req` | 设置密钥 |
| ME_SET_CONTROL_PORT_REQ | 0x1820 | - | 启用 802.1X 控制端口 |

### 固件事件与 CFM

芯片通过 BULK IN 发送事件和 CFM（确认）:
- `MM_START_CFM` (0x0001) — LMAC 初始化完成
- `SCAN_RESULT_IND` (0x0804) — 扫描结果
- `SM_CONNECT_CFM` (0x1001) — 连接完成
- `SM_DISCONNECT_IND` (0x1006) — 断开通知
- `MM_KEY_ADD_CFM` (0x0031) — 密钥设置完成
- 数据帧 (Ethernet 帧) — 直接写 TAP

## wiphy_stub.c — 精简 struct 替换

FullMAC 代码中大量使用 `struct wiphy *wiphy`、`struct net_device *dev`、`struct wireless_dev *wdev`。我们不删这些引用，而是提供**精简桩定义**，只保留 FullMAC 内部实际访问的字段：

```c
// wiphy_stub.h
struct wiphy {
    void *priv;              // → struct rwnx_hw *
    char fw_version[64];
    // ... 其他 FullMAC 内部用到的字段
};

struct net_device {
    void *ieee80211_ptr;     // → struct wireless_dev *
    char name[IFNAMSIZ];
    // ... 其他 FullMAC 内部用到的字段
};

struct wireless_dev {
    struct wiphy *wiphy;
    struct net_device *netdev;
    // ... 其他 FullMAC 内部用到的字段
};
```

**注意:** 这不是兼容层（不模拟内核行为），只是让现有代码编译通过的结构体骨架。

## 实施步骤

### Step 1: 复制 FullMAC 核心源文件

```bash
# 从内核源码复制需要的文件到 aicfw-usermode/src/fullmac/
cp src/USB/driver_fw/drivers/aic8800/aic8800_fdrv/{rwnx_msg_tx,rwnx_msg_rx,rwnx_main,rwnx_cmds,rwnx_rx,rwnx_tx,rwnx_cfgfile,rwnx_platform,rwnx_mod_params,rwnx_utils,ipc_host,aicwf_usb,aicwf_txrxif}.{c,h} \
   aicfw-usermode/src/fullmac/
```

### Step 2: 创建 wiphy_stub.c/h — 精简结构体定义

- 从内核头文件提取 `struct wiphy`、`struct net_device`、`struct wireless_dev` 中 FullMAC 实际用到的字段
- 创建桩定义

### Step 3: 创建 rf_kill_stub.c — RF kill 空实现

- `wiphy_rfkill_set_hw_state()` → 空函数
- `wiphy_rfkill_start_polling()` → 空函数  
- `wiphy_rfkill_stop_polling()` → 空函数

### Step 4: 逐个修改 FullMAC 源文件去 cfg80211（按顺序）

1. **rwnx_msg_tx.c / rwnx_msg_rx.c** — 去掉 `cfg80211_*` include，去掉 `cfg80211_*` 事件调用，替换为空或直接回调
2. **rwnx_main.c** — 去掉 `cfg80211_ops`，去掉 `wiphy_register()`，`rwnx_add_if()` 不再创建 `struct wireless_dev`
3. **rwnx_cmds.c** — 去掉 `cfg80211_scan_done()`、`cfg80211_connect_result()` 等
4. **rwnx_rx.c** — 数据帧直接写 TAP fd，管理帧不上报 cfg80211
5. **rwnx_tx.c** — 去掉 cfg80211 统计接口
6. **rwnx_cfgfile.c** — 去掉 regulatory domain 设置
7. **aicwf_usb.c / aicwf_txrxif.c** — 去掉 netif_* 调用

### Step 5: 适配 Makefile，编译验证

## 不在 POC 范围内

- wpa_supplicant 集成
- WPA/WPA2 加密协商（Open network only）
- AP 模式
- 扫描结果自动刷新
- USB 热插拔
- 错误恢复
- 除 8800D80 以外的芯片变体

## 与 v1/v2 方案的对比

| | v1 (FullMAC + compat) | v2 (直连 IPC，从头写) | v3 (修改 FullMAC，去 cfg80211) |
|---|---|---|---|
| 源文件数 | 40+ | 6 | ~13 (FullMAC 核心) + 4 (用户态层) |
| FullMAC 代码 | 原封不动 | 不参与编译 | 保留核心，手术裁剪 |
| cfg80211 处理 | compat.h 桩 | 无 | 直接删除，替换为精简桩 |
| 编译复杂度 | 极高（300+ 错误） | 极低 | 中等（核心 IPC 耦合度低） |
| 可靠性 | 依赖 compat 正确性 | 依赖新代码正确性 | 依赖已验证的 FullMAC 逻辑 |
| 可维护性 | 差（内核 API 变更） | 好 | 中（FullMAC 核心逻辑不变） |
| 功能 | 完整 cfg80211 | Station 基本功能 | Station 基本功能 |
| 优势 | 功能全 | 最轻量 | **利用已有成熟代码，避免重写 IPC 状态机** |
