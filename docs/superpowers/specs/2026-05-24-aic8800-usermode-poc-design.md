# AIC8800 用户态 FullMAC 驱动 POC 设计

> 目标：在 FreeBSD/arm64 (Rockchip RK3528A) 上，将 AIC8800 USB FullMAC 驱动完全在用户态运行，通过 TAP 设备提供网络功能。

## 1. 组件分解

```
aicfw-usermode/
├── src/
│   ├── main.c              # 入口: 参数解析, 初始化, 启动线程
│   ├── fw_loader.c/.h      # 固件加载 (libusb, 仅启动时)
│   ├── usb_transport.c/.h  # USB BULK I/O 封装 (libusb 同步)
│   ├── fullmac/            # 内核源码原封不动移植
│   │   └── ... (rwnx_*.c, aicwf_*.c, ipc_host.c 等)
│   ├── cfg80211_shim.c/.h  # 精简 cfg80211 替换层
│   ├── tap_iface.c/.h      # TAP 设备管理
│   ├── compat.h            # Linux 内核 API 兼容宏
│   └── aicwf_debug.h       # 日志宏
├── firmware/               # 从 aic8800-firmware 包提取
└── Makefile                # GNU Make, CC=cc
```

**核心原则**：
- `fullmac/` 下源码**一个字符不改**，通过 `compat.h` 做内核 API 映射
- `cfg80211_shim.c` 全新编写，提供精简 `struct wiphy` / `cfg80211_ops`
- TAP 设备为 FreeBSD 原生接口，无第三方依赖

## 2. 线程模型

```
main()
  │
  ├─► fw_loader_init()           // 一次性: 加载固件 → 芯片重枚举
  ├─► tap_init()                 // 创建/打开 /dev/tapX
  │
  ├─► pthread_create(cmd_thread)  // 控制面
  │     loop: select(wpa_ctrl_fd, bulk_in_events)
  │       ├─ wpa 命令 → cfg80211_shim → RWNX IPC → BULK OUT
  │       └─ 固件事件/CFM (从 rx_thread 环形队列来)
  │
  ├─► pthread_create(rx_thread)   // 数据面 RX
  │     loop: libusb_bulk_transfer(BULK IN)
  │       ├─ 数据帧 → write(tap_fd)
  │       └─ 事件/CFM → 环形队列 → uv_async_send → cmd_thread
  │
  └─► pthread_create(tx_thread)   // 数据面 TX
        loop: read(tap_fd) → libusb_bulk_transfer(BULK OUT)
```

## 3. 固件加载流程

```
[1] libusb 打开 (VID:PID 匹配)
[2] 读芯片 ID 寄存器 (DBG_MEM_READ_REQ)
[3] system_config()     // 写寄存器配置表 (DBG_MEM_WRITE_REQ 序列)
[4] patch_config()      // 写补丁表
[5] upload_firmware()   // 分块: fmacfw + adid + patch (DBG_MEM_BLOCK_WRITE_REQ)
[6] start_app()         // DBG_START_APP_REQ, reqcfm=0
[7] 释放 libusb → 芯片重枚举 → 重新打开 (新 PID)
[8] FullMAC 初始化 (MM_START_REQ 等)
```

详见 `docs/aic8800-userspace-firmware-loading.md`。

## 4. cfg80211 替换层

提供精简版 `struct aic_cfg80211`：

```c
struct aic_cfg80211 {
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
    uint8_t ptk[32];

    /* 回调 */
    void (*scan_complete)(void *ctx);
    void (*connect_complete)(void *ctx, int status);
    void (*disconnect)(void *ctx);
};
```

**核心操作 → RWNX IPC 映射**：

| 操作 | IPC 消息 |
|------|----------|
| start() | MM_START_REQ |
| scan(channels) | SCAN_START_REQ |
| connect(bssid, ssid, freq) | SM_CONNECT_REQ |
| authenticate() | SM_AUTHENTICATE_REQ |
| associate() | SM_ASSOCIATE_REQ |
| add_key() | MM_KEY_ADD_REQ |
| disconnect() | SM_DISCONNECT_REQ |

每个操作是 IPC 消息的薄封装：序列化参数 → 发送 → 等待 CFM → 返回。

## 5. TAP 设备

```c
int tap_fd = open("/dev/tap", O_RDWR);
ioctl(tap_fd, TAPGIFNAME, &ifr);  // 获取 tap0
// ifconfig tap0 up
```

数据路径：BULK IN → Ethernet 帧 → `write(tap_fd)`，`read(tap_fd)` → Ethernet 帧 → BULK OUT。FullMAC 固件已处理 802.11 成帧/去帧。

## 6. wpa_supplicant 集成

**POC 阶段暂不集成**。先用硬编码 SSID/PSK 或 Open network 验证连接。后续通过 Unix domain socket 对接标准 wpa_supplicant driver wrapper 接口。

## 7. 构建系统

GNU Make，`CC=cc`，无外部依赖（仅 `libusb`, `libpthread`）。

```makefile
CC ?= cc
CFLAGS += -pthread -I src -I src/fullmac/...
LDLIBS = -lusb -lpthread
```

fullmac 源文件列表从内核 Makefile 的 `$(MODULE_NAME)-y` 变量自动提取。

## 8. 错误处理 (POC)

| 场景 | 处理 |
|------|------|
| 任何错误 | `fprintf(stderr, ...)` + `exit(1)` |

POC 阶段不用区分错误类型，不实现恢复逻辑，由外部进程管理器重启。

## 9. 验证计划

1. 固件加载验证：确认芯片重枚举成功
2. SCAN 验证：手动触发扫描，打印 AP 列表
3. Station 连接 + ping：硬编码 open SSID，验证网络连通性

## 10. 不在此 POC 范围内

- AP 模式
- Monitor 模式
- P2P
- USB 热插拔
- 功率管理
- wpa_supplicant 集成
- 单元测试
