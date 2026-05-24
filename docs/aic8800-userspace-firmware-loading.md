# AIC8800 用户态固件加载技术文档

## 概述

AIC8800 芯片上电后，片内 BootROM 通过 USB 枚举为一个 Vendor-Specific 设备。此时需要在主机端通过 USB Bulk 传输，将 WiFi/BT 固件写入芯片 RAM 并启动。Linux 内核驱动 (`aic_load_fw`) 实现了这一过程，但完全可以用 libusb 在用户态完成。

**核心思路**：通过 USB Bulk 端点向芯片 BootROM 已运行的 LMAC 固件发送 Debug 命令（DBG_MEM_BLOCK_WRITE_REQ），将固件分块写入指定 RAM 地址，最后发送 DBG_START_APP_REQ 启动固件。

---

## 1. USB 设备识别

### Vendor/Product ID 表

| VID    | PID    | 芯片型号        | 说明                |
|--------|--------|-----------------|---------------------|
| 0xA69C | 0x8800 | AIC8800 (初版)  | 单一 WiFi+BT        |
| 0xA69C | 0x8801 | AIC8801         | 固件重枚举后 PID     |
| 0xA69C | 0x8D80 | AIC8800D80      | D80 单芯片           |
| 0xA69C | 0x8D81 | AIC8800D81      | D80 固件加载后 PID   |
| 0xA69C | 0x8D40 | AIC8800D40      | D40 变体             |
| 0xA69C | 0x8D41 | AIC8800D41      | D40 固件加载后 PID   |
| 0x368B | 0x8D90 | AIC8800D80X2    | D80 双芯片 (V2 VID)  |
| 0x368B | 0x8D91 | AIC8800D81X2    | D80X2 固件加载后 PID |
| 0x368B | 0x8D99 | AIC8800D89X2    | D80X2 另一后 PID     |
| 0x368B | 0x8D92 | AIC8800D40X2    | D40 双芯片           |

### 设备特征
- **设备类别**：`bDeviceClass = 0x00` (每接口定义) 或 `0xEF` (Misc)
- **接口类别**：`bInterfaceClass = 0xFF` (Vendor Specific), `bInterfaceSubClass = 0xFF`, `bInterfaceProtocol = 0xFF`
- **配置数**：`bNumConfigurations = 1`
- **接口数**：`bNumInterfaces = 1` 或 `3`

---

## 2. USB 端点识别

AIC8800 BootROM 提供 2 个 Bulk 端点（部分芯片有独立的 Message EP）：

```
端点 0: BULK IN   (数据接收，主机 ← 芯片)
端点 1: BULK OUT  (数据发送，主机 → 芯片)
```

用 libusb 获取：

```c
libusb_device_handle *handle = libusb_open_device_with_vid_pid(ctx, vid, pid);
libusb_claim_interface(handle, 0);

// 遍历端点描述符找到 BULK IN / BULK OUT
// 端点地址最高位：bit7=1 为 IN, bit7=0 为 OUT
// bmAttributes & 0x03 == 0x02 表示 BULK
```

---

## 3. 通信协议：LMAC IPC Message over USB Bulk

### 3.1 USB 传输帧格式

所有命令和数据通过 **BULK OUT** 端点发送，格式如下（小端序）：

```
Offset  Size  Field         Description
------  ----  -----         -----------
0       2     total_len     总长度 = payload + 8
2       1     type          0x11 = 命令消息
3       1     reserved      0
4       4     dummy         占位 (0)
8       2     msg_id        消息 ID (含 task_id 高6位 + msg_idx 低10位)
10      2     dest_id       目标 Task ID (通常是 TASK_DBG = 1)
12      2     src_id        源 Task ID (固定 DRV_TASK_ID = 100)
14      2     param_len     参数长度 (字节)
16      N     param[]       参数字节 (必须按 u32 对齐)
```

消息 ID 编码：
```
msg_id = (task_id << 10) | msg_index
```

### 3.2 关键消息 ID

| 消息                | msg_id | 说明                  |
|---------------------|--------|-----------------------|
| DBG_MEM_READ_REQ    | 0x0400 | 读芯片内存             |
| DBG_MEM_WRITE_REQ   | 0x0402 | 写芯片内存 (4字节)      |
| DBG_MEM_BLOCK_WRITE_REQ | 0x0406 | 写芯片内存块 (≤1024字节) |
| DBG_START_APP_REQ   | 0x040A | 从指定地址启动固件       |
| DBG_MEM_MASK_WRITE_REQ | 0x040E | 带掩码的写内存          |

### 3.3 各消息参数结构

**DBG_MEM_BLOCK_WRITE_REQ (0x0406)**:
```c
struct {
    uint32_t memaddr;   // 目标 RAM 地址
    uint32_t memsize;   // 数据长度 (字节，最大 1024)
    uint8_t  memdata[mem_size]; // 固件数据
};
// 总 param_len = 8 + memsize
```

**DBG_MEM_WRITE_REQ (0x0402)**:
```c
struct {
    uint32_t memaddr;   // 目标 RAM 地址
    uint32_t memdata;   // 32 位数据
};
// param_len = 8
```

**DBG_START_APP_REQ (0x040A)**:
```c
struct {
    uint32_t bootaddr;  // 固件启动地址
    uint32_t boottype;  // 启动类型: 1=AUTO, 3=REBOOT
};
// param_len = 8
```

### 3.4 请求-确认机制

对于 `DBG_MEM_BLOCK_WRITE_REQ` 和 `DBG_MEM_WRITE_REQ`：
- 发送请求后必须等待确认 (CFM)
- 确认通过 **BULK IN** 端点接收
- 确认消息格式与请求相同，但 `msg_id` 对应 CFM 消息 ID (REQ 的 msg_id + 1)
- 等待超时 5000ms

对于 `DBG_START_APP_REQ`：
- **不需要** 等待确认 (reqcfm=0)
- 发送后芯片立即跳转执行固件

---

## 4. 固件加载完整流程 (以 AIC8800 D80 为例)

### 4.1 步骤总览

```
1. 打开 USB 设备，获取 Bulk IN/OUT 端点
2. 读取芯片 ID (DBG_MEM_READ_REQ)
3. 写系统配置表 (system_config) → 一系列 DBG_MEM_WRITE_REQ
4. 写补丁表 (patch_config) → DBG_MEM_WRITE_REQ 序列
5. 上传主固件到 RAM (DBG_MEM_BLOCK_WRITE_REQ 循环)
6. 上传 ADID 固件
7. 上传 Patch 固件
8. 可选的 ext_patch 加载
9. 配置 RF (DBG_MEM_MASK_WRITE_REQ)
10. 启动固件 (DBG_START_APP_REQ)
11. 芯片重枚举（新 PID），WiFi 驱动接管
```

### 4.2 详细步骤

#### Step 1: 读取芯片 ID (确认芯片版本)

```c
// 发送 DBG_MEM_READ_REQ
// memaddr = 0x40500020 (芯片 ID 寄存器)
// 等待 DBG_MEM_READ_CFM 获取 chip_id
// chip_id 决定后续固件文件名和地址
```

通过 `chip_id` (如 `CHIP_REV_U02` / `CHIP_REV_U03` / `CHIP_SUB_REV_U04`) 确定芯片版本。

#### Step 2: 写系统配置表 (system_config)

将芯片特定的寄存器配置通过一系列 `DBG_MEM_WRITE_REQ` 写入。内核驱动中，这些表以 `(地址, 值)` 对的形式硬编码在 `system_config_8800()`, `system_config_8800d80()`, `system_config_8800d80x2()` 函数中。

每个写操作格式：
```
msg_id = DBG_MEM_WRITE_REQ (0x0402)
param: 目标地址 (u32) | 写入值 (u32)
```

#### Step 3: 写补丁配置

与 Step 2 类似，将补丁表写入芯片。补丁表定义了各固件组件的加载地址和大小。

#### Step 4: 上传主固件

使用 `DBG_MEM_BLOCK_WRITE_REQ` 将固件文件分块写入 RAM：

```
对于 AIC8800 (初版，普通模式):
  1. fmacfw.bin (RF 固件) → RAM 地址 0x00110000
  2. fw_adid.bin         → RAM 地址 0x00161928
  3. fw_patch.bin        → RAM 地址 0x00100000

对于 AIC8800D80 (普通模式):
  1. fmacfw_8800d80_u02.bin  → RAM 地址 0x100000
  2. fw_adid_8800d80_u02.bin → RAM 地址 0x00201940
  3. fw_patch_8800d80_u02.bin → RAM 地址 0x0020B2B0
  
  可选:
  4. fw_patch_8800d80_u02_ext0.bin (扩展补丁)

对于 AIC8800D80X2 (普通模式):
  1. fmacfw_8800d80x2.bin       → RAM 地址 0x128000
  2. fw_adid_8800d80x2_u05.bin  → RAM 地址 0x003018f8
  3. fw_patch_8800d80x2_u05.bin → RAM 地址 0x0030b48c
  4. lmacfw_rf_8800d80x2.bin    → RF 专用地址
```

**分块上传算法**：
```
size = 固件文件大小
offset = 0
while offset < size:
    chunk_size = min(1024, size - offset)
    发送 DBG_MEM_BLOCK_WRITE_REQ {
        memaddr = 目标 RAM 地址 + offset
        memsize = chunk_size
        memdata = 固件数据[offset..offset+chunk_size]
    }
    等待 DBG_MEM_BLOCK_WRITE_CFM
    offset += chunk_size
```

#### Step 5: 启动固件

```
发送 DBG_START_APP_REQ {
    bootaddr = 主固件 RAM 地址
    boottype = 1 (HOST_START_APP_AUTO)
}
// 注意：此消息的 reqcfm=0，不需要等待回复
```

#### Step 6: 芯片重枚举

固件启动后，芯片以新 PID 重新枚举 USB：
- D80: 0x8800 → 0x8801, 0x8D80 → 0x8D81, 0x8D40 → 0x8D41
- D80X2: 0x8D90 → 0x8D91/0x8D99

此时可以释放 libusb 句柄，让系统的 `aic8800_fdrv` 或 `aic_btusb` 驱动接管。

---

## 5. 各芯片 RAM 地址与固件文件对照

### AIC8800 (初版) — 普通模式

| 固件文件             | RAM 地址      |
|----------------------|---------------|
| fmacfw.bin           | 0x00110000    |
| fw_adid.bin          | 0x00161928    |
| fw_patch_table.bin   | 0x00100000    |
| fw_patch.bin         | 0x00100000    |
| aic_userconfig.txt   | (通过 cfgfile 解析) |

### AIC8800D80 — U02 固件

| 固件文件                       | RAM 地址      |
|--------------------------------|---------------|
| fmacfw_8800d80_u02.bin         | 0x00100000    |
| fw_adid_8800d80_u02.bin        | 0x002017E0    |
| fw_patch_8800d80_u02.bin       | 0x0020B2B0    |
| fw_patch_8800d80_u02_ext0.bin  | (ext)         |
| lmacfw_rf_8800d80_u02.bin      | RF 专用地址    |
| aic_powerlimit_8800d80.txt     | (cfgfile)     |
| aic_userconfig_8800d80.txt     | (cfgfile)     |

### AIC8800D80 — U04 固件

| 固件文件                       | RAM 地址      |
|--------------------------------|---------------|
| fmacfw_8800d80_u02.bin         | 0x00120000    |
| fw_patch_8800d80_u04.bin       | (由补丁表决定)  |

### AIC8800D80X2 — U05 固件

| 固件文件                           | RAM 地址      |
|------------------------------------|---------------|
| fmacfw_8800d80x2.bin               | 0x00128000    |
| fw_adid_8800d80x2_u05.bin          | 0x003018f8    |
| fw_patch_8800d80x2_u05.bin         | 0x0030b48c    |
| fw_patch_8800d80x2_u05_ext0.bin    | (ext)         |
| lmacfw_rf_8800d80x2.bin            | RF 专用地址    |
| aicbt.conf                         | (cfgfile)     |

> **注意**：不同固件版本 (u02/u03/u04/u05) 的 RAM 地址不同。这些地址在固件补丁表头中定义 (`aicbt_patch_info_t`)，理想情况下应解析固件镜像头来获取地址，而非硬编码。

---

## 6. 固件文件路径

Debian 包将固件安装到：
```
/lib/firmware/aic8800_fw/USB/<芯片型号>/<文件名>
```

例如 D80：
```
/lib/firmware/aic8800_fw/USB/aic8800D80/fmacfw_8800d80_u02.bin
/lib/firmware/aic8800_fw/USB/aic8800D80/fw_adid_8800d80_u02.bin
/lib/firmware/aic8800_fw/USB/aic8800D80/fw_patch_8800d80_u02.bin
...
```

---

## 7. libusb 实现伪代码

```c
#include <libusb.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define VID_AIC         0xA69C
#define VID_AIC_V2      0x368B

// 固件上传地址
#define RAM_FW_ADDR          0x00110000
#define RAM_ADID_ADDR        0x00161928
#define RAM_PATCH_ADDR       0x00100000

// 消息 ID
#define TASK_DBG             1
#define DRV_TASK_ID          100
#define DBG_MEM_WRITE_REQ    0x0402
#define DBG_MEM_WRITE_CFM    0x0403
#define DBG_MEM_BLOCK_WRITE_REQ 0x0406
#define DBG_MEM_BLOCK_WRITE_CFM 0x0407
#define DBG_START_APP_REQ    0x040A

#define HOST_START_APP_AUTO  1
#define CMD_TX_TIMEOUT       5000

// 构造 LMAC 消息帧并发送
int send_lmac_msg(libusb_device_handle *h, uint8_t ep_out,
                  uint16_t msg_id, uint16_t dest_id, uint16_t src_id,
                  const uint8_t *param, uint16_t param_len)
{
    uint8_t buf[2048];
    int idx = 0;

    // 帧头: total_len (2) + type (0x11) + reserved (0)
    uint16_t total = 8 + param_len;  // 8 = header fields after dummy
    buf[idx++] = total & 0xFF;
    buf[idx++] = (total >> 8) & 0x0F;
    buf[idx++] = 0x11;
    buf[idx++] = 0x00;
    // dummy word
    memset(&buf[idx], 0, 4); idx += 4;
    // lmac_msg header
    buf[idx++] = msg_id & 0xFF;
    buf[idx++] = (msg_id >> 8) & 0xFF;
    buf[idx++] = dest_id & 0xFF;
    buf[idx++] = (dest_id >> 8) & 0xFF;
    buf[idx++] = src_id & 0xFF;
    buf[idx++] = (src_id >> 8) & 0xFF;
    buf[idx++] = param_len & 0xFF;
    buf[idx++] = (param_len >> 8) & 0xFF;
    // param data
    if (param && param_len) {
        memcpy(&buf[idx], param, param_len);
        idx += param_len;
    }

    int transferred = 0;
    return libusb_bulk_transfer(h, ep_out, buf, idx, &transferred, CMD_TX_TIMEOUT);
}

// 接收确认消息
int recv_cfm(libusb_device_handle *h, uint8_t ep_in, uint16_t expected_id)
{
    uint8_t buf[512];
    int transferred = 0;
    int r = libusb_bulk_transfer(h, ep_in, buf, sizeof(buf), &transferred, CMD_TX_TIMEOUT);
    if (r < 0) return r;
    // 验证 msg_id == expected_id
    uint16_t rx_id = buf[8] | (buf[9] << 8);
    if (rx_id != expected_id) return -1;
    return 0;
}

// 写 32 位寄存器
int mem_write(libusb_device_handle *h, uint8_t ep_out, uint8_t ep_in,
              uint32_t addr, uint32_t val)
{
    uint8_t param[8];
    memcpy(&param[0], &addr, 4);
    memcpy(&param[4], &val, 4);
    int r = send_lmac_msg(h, ep_out, DBG_MEM_WRITE_REQ, TASK_DBG, DRV_TASK_ID, param, 8);
    if (r < 0) return r;
    return recv_cfm(h, ep_in, DBG_MEM_WRITE_CFM);
}

// 分块上传固件
int upload_firmware(libusb_device_handle *h, uint8_t ep_out, uint8_t ep_in,
                    uint32_t addr, const uint8_t *data, uint32_t size)
{
    uint32_t offset = 0;
    while (offset < size) {
        uint32_t chunk = (size - offset > 1024) ? 1024 : (size - offset);

        uint8_t param[8 + 1024];
        memcpy(&param[0], &addr, 4);
        memcpy(&param[4], &chunk, 4);
        memcpy(&param[8], data + offset, chunk);

        int r = send_lmac_msg(h, ep_out, DBG_MEM_BLOCK_WRITE_REQ,
                              TASK_DBG, DRV_TASK_ID, param, 8 + chunk);
        if (r < 0) return r;
        r = recv_cfm(h, ep_in, DBG_MEM_BLOCK_WRITE_CFM);
        if (r < 0) return r;

        addr += chunk;
        offset += chunk;
    }
    return 0;
}

// 启动固件
int start_app(libusb_device_handle *h, uint8_t ep_out,
              uint32_t boot_addr, uint32_t boot_type)
{
    uint8_t param[8];
    memcpy(&param[0], &boot_addr, 4);
    memcpy(&param[4], &boot_type, 4);
    // START_APP 不需要等待确认 (reqcfm=0)
    return send_lmac_msg(h, ep_out, DBG_START_APP_REQ, TASK_DBG, DRV_TASK_ID, param, 8);
}

// 主流程
int load_aic8800_firmware(uint16_t vid, uint16_t pid)
{
    libusb_context *ctx = NULL;
    libusb_init(&ctx);

    libusb_device_handle *h = libusb_open_device_with_vid_pid(ctx, vid, pid);
    libusb_claim_interface(h, 0);

    // 发现端点
    uint8_t ep_out = 0, ep_in = 0;
    // ... 遍历配置描述符找 BULK IN/OUT ...

    // 1. 读取所有固件到内存
    uint8_t *fw_rf = read_file("/lib/firmware/aic8800_fw/USB/aic8800/fmacfw.bin", &fw_rf_size);
    uint8_t *fw_adid = read_file("/lib/firmware/aic8800_fw/USB/aic8800/fw_adid.bin", NULL);
    uint8_t *fw_patch = read_file("/lib/firmware/aic8800_fw/USB/aic8800/fw_patch.bin", NULL);

    // 2. 写系统配置 (根据芯片型号选择不同的寄存器表)
    mem_write(h, ep_out, ep_in, 0x40500048, 0x00110000);
    // ... 更多寄存器配置 ...

    // 3. 上传固件
    upload_firmware(h, ep_out, ep_in, RAM_FW_ADDR, fw_rf, fw_rf_size);
    upload_firmware(h, ep_out, ep_in, RAM_ADID_ADDR, fw_adid, fw_adid_size);
    upload_firmware(h, ep_out, ep_in, RAM_PATCH_ADDR, fw_patch, fw_patch_size);

    // 4. 启动
    start_app(h, ep_out, RAM_FW_ADDR, HOST_START_APP_AUTO);

    libusb_release_interface(h, 0);
    libusb_close(h);
    libusb_exit(ctx);
    return 0;
}
```

---

## 8. 重要注意事项

### 8.1 寄存器配置表

每个芯片型号有自己特定的寄存器初始化序列。这些值硬编码在内核驱动的 `system_config_*()` / `rf_config()` / `patch_config()` 函数中，以 `{地址, 值}` 数组形式存在。**用户态实现需要将这些表导出或解析内核源码提取**。

关键文件：
- `aicwf_usb.c: system_config_8800()` (~行1070), `system_config_8800d80()` (aic_compat_8800d80.c), `system_config_8800d80x2()` (aic_compat_8800d80x2.c)
- 对应的 `syscfg_tbl[]`, `patch_tbl[]`, `bt_config_tbl[]`, `rf_tbl_masked[]` 等数组

### 8.2 不同芯片的下载流程差异

- **AIC8800 (初版)**：`aicfw_download_fw_8800()` — 直接上传 3 个固件到固定地址，然后启动
- **D80**：`aicfw_download_fw_8800d80()` — 有多个固件版本 (u02/u04)，地址和文件名不同，需要解析补丁信息头 `aicbt_patch_info_t` 来动态获取地址
- **D80X2**：`aicfw_download_fw_8800d80x2()` — 最复杂，有独立的 LMAC RF 固件地址，支持 ext_patch

### 8.3 固件文件与配置文件的加载顺序

除了二进制固件外，还需要上传配置文件（`.txt`）：
- `aic_userconfig.txt` / `aic_userconfig_8800d80.txt` — WiFi 用户配置
- `aic_powerlimit_8800d80.txt` — 功率限制表
- `aicbt.conf` — 蓝牙配置 (D80X2)

这些文件通过 `rwnx_cfgfile.c` 中的 `rwnx_request_firmware_common()` 加载，然后写入芯片 RAM。

### 8.4 固件重枚举处理

固件启动后，芯片会以新 PID 重新枚举 USB。用户态加载器需要：
1. 发送 `DBG_START_APP_REQ` 后释放设备
2. 等待新设备出现（或让内核驱动接管）
3. 新设备对应的 PID 是 D81/D41 系列

### 8.5 与内核驱动共存

如果用户态已经加载了固件，后续再加载内核模块 `aic_load_fw` 时，由于 `fw_loaded` 标志和 PID 已变化，内核驱动会直接返回而不重复加载。

---

## 9. 风险与限制

1. **寄存器配置表需从内核源码提取** — 这是实现的最大障碍。配置表包含芯片特定的寄存器初始化值，不能猜错地址或值，否则可能导致芯片异常。
2. **芯片版本兼容性** — 不同固件版本 (u02/u03/u04/u05) 的地址和文件名完全不同。
3. **时序敏感性** — 内核驱动通过 `wait_event_timeout` 等待确认，超时 5 秒。用户态实现需要类似的超时处理。
4. **仅适用于 USB 接口** — SDIO 和 PCIe 接口的加载机制完全不同，不适用本文档。
