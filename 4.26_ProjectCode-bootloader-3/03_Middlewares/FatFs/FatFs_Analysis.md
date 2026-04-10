
# FatFS + SD卡 移植适配分析

## 1. 整体架构

项目采用经典分层架构，调用链路如下：

```
应用层 (main.c)
    ↓  f_open / f_read / f_write ...
FatFS 核心库 (ff.c)
    ↓  disk_initialize / disk_read / disk_write / disk_ioctl
diskio.c  ← 移植适配层（需要修改的文件）
    ↓  bsp_sd_init / bsp_sd_readblocks / bsp_sd_writeblocks ...
bsp_sd.c  ← BSP 驱动层
    ↓  HAL_SD_Init / HAL_SD_ReadBlocks / HAL_SD_WriteBlocks ...
STM32 HAL 库 (stm32f1xx_hal_sd.c → stm32f1xx_ll_sdmmc.c)
    ↓
SDIO 硬件外设
```

移植 FatFS 本质上只需要改两个文件：
1. `diskio.c` — 适配底层驱动
2. `ffconf.h` — 功能配置

---

## 2. diskio.c — 核心适配层

路径：`03_Middlewares/FatFs/diskio.c`

这个文件是 FatFS 与硬件之间的"胶水层"，实现了 FatFS 要求的 5 个底层接口。

### 2.1 disk_initialize（初始化）

```c
DSTATUS disk_initialize(BYTE pdrv)
{
    int result = bsp_sd_init();
    if(result == 0) {
        isDiskNotInited = 0;  // 标记已初始化
        return 0;
    }
    return STA_NOINIT;
}
```

- 直接调用 `bsp_sd_init()` 完成 SDIO 外设 + SD 卡初始化
- 用静态变量 `isDiskNotInited` 记录初始化状态，供 `disk_ioctl` 做前置检查

### 2.2 disk_status（状态查询）

```c
DSTATUS disk_status(BYTE pdrv)
{
    int result = bsp_sd_get_card_state();
    if(result == 0) return 0;
    return STA_NOINIT;
}
```

- 通过查询 SD 卡是否处于 `TRANSFER` 状态来判断是否就绪

### 2.3 disk_read / disk_write（读写）

读写逻辑结构一致，以读为例：

```c
DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    DRESULT res = RES_ERROR;
    uint32_t timeout = 100000;

    if(bsp_sd_readblocks((uint32_t*)buff, (uint32_t)(sector), count, 100000000) == 0)
    {
        while(bsp_sd_get_card_state() != 0)  // 等待 SD 卡回到空闲
        {
            if (timeout-- == 0) return RES_ERROR;
        }
        res = RES_OK;
    }
    return res;
}
```

- 读写完成后有一个轮询等待 SD 卡回到空闲状态的逻辑
- 带超时保护（`timeout = 100000`），防止死循环

### 2.4 disk_ioctl（控制命令）

处理 4 种命令：

| 命令 | 作用 | 数据来源 |
|------|------|----------|
| `CTRL_SYNC` | 同步（确认写完成） | 直接返回 OK |
| `GET_SECTOR_COUNT` | 获取总扇区数 | `CardInfo.LogBlockNbr` |
| `GET_SECTOR_SIZE` | 获取扇区大小 | `CardInfo.LogBlockSize` |
| `GET_BLOCK_SIZE` | 获取擦除块大小 | `CardInfo.LogBlockSize` |

- 这些信息通过 `bsp_sd_get_card_info()` 从 HAL 层获取
- 执行前会检查 `isDiskNotInited` 标志，未初始化则返回 `RES_NOTRDY`

---

## 3. ffconf.h — FatFS 功能配置

路径：`03_Middlewares/FatFs/ffconf.h`

当前配置的关键选项：

| 配置项 | 值 | 含义 |
|--------|-----|------|
| `FF_FS_READONLY` | 0 | 读写模式 |
| `FF_FS_MINIMIZE` | 0 | 保留全部 API |
| `FF_USE_MKFS` | 0 | 未启用格式化 |
| `FF_USE_LFN` | 0 | 未启用长文件名 |
| `FF_CODE_PAGE` | 932 | 日文编码页 |
| `FF_VOLUMES` | 1 | 单逻辑盘（SD卡） |
| `FF_MIN_SS / FF_MAX_SS` | 512 | 固定 512 字节扇区 |
| `FF_FS_NORTC` | 0 | 使用 RTC 获取时间戳 |
| `FF_FS_REENTRANT` | 0 | 未启用线程安全 |

### 注意事项

1. `FF_CODE_PAGE = 932` 是日文编码页，如果文件名包含中文，应改为 `936`（简体中文 GBK）
2. `FF_USE_LFN = 0` 意味着只支持 8.3 短文件名（如 `TEST.TXT`），不支持长文件名

---

## 4. bsp_sd.c — BSP 驱动层

路径：`05_BSP/bsp_sd.c`

### 4.1 SDIO 硬件配置

```c
hsd.Instance = SDIO;
hsd.Init.ClockEdge = SDIO_CLOCK_EDGE_RISING;        // 上升沿采样
hsd.Init.ClockBypass = SDIO_CLOCK_BYPASS_DISABLE;
hsd.Init.ClockPowerSave = SDIO_CLOCK_POWER_SAVE_DISABLE;
hsd.Init.BusWide = SDIO_BUS_WIDE_1B;                // 先用 1 位初始化
hsd.Init.HardwareFlowControl = SDIO_HARDWARE_FLOW_CONTROL_DISABLE;
hsd.Init.ClockDiv = 18;                              // 分频系数
```

- 初始化流程：先以 1 位总线宽度初始化，成功后再切换到 4 位宽总线（`SDIO_BUS_WIDE_4B`）
- 这是 SD 卡标准协议要求的

### 4.2 GPIO 引脚映射

```
PC8  → SDIO_D0
PC9  → SDIO_D1
PC10 → SDIO_D2
PC11 → SDIO_D3
PC12 → SDIO_CK
PD2  → SDIO_CMD
```

标准的 STM32F1 SDIO 引脚配置。

### 4.3 BSP 层 API 一览

| 函数 | 作用 | 返回值 |
|------|------|--------|
| `bsp_sd_init()` | 初始化 SD 卡（含 GPIO 检测 + SDIO 初始化 + 4 位宽总线） | 0 成功 / 1 失败 |
| `bsp_sd_readblocks()` | 读取指定块数据 | 0 成功 / 1 失败 |
| `bsp_sd_writeblocks()` | 写入指定块数据 | 0 成功 / 1 失败 |
| `bsp_sd_erase()` | 擦除指定地址范围 | 0 成功 / 1 失败 |
| `bsp_sd_get_card_state()` | 查询 SD 卡是否空闲 | 0 空闲 / 1 忙 |
| `bsp_sd_get_card_info()` | 获取 SD 卡信息（容量、块大小等） | void |
| `bsp_sd_isDetected()` | 检测 SD 卡是否插入 | 1 已插入 / 0 未插入 |

### 4.4 get_fattime — RTC 时间戳

```c
DWORD get_fattime(void)
{
    RTCTime_t dt = rx8111ce_get_time();
    return ((DWORD)((dt.year - 1980)<<25) |
            (DWORD)(dt.month << 21) |
            (DWORD)(dt.day << 16) |
            (DWORD)(dt.hour << 11) |
            (DWORD)(dt.min << 5) |
            (DWORD)(dt.sec >> 1));
}
```

- FatFS 要求的时间戳回调函数
- 从外部 RTC 芯片 RX8111CE 获取时间，按 FAT 时间格式打包返回
- 因为 `ffconf.h` 中 `FF_FS_NORTC = 0`，FatFS 会调用此函数给文件打时间戳

---

## 5. ffsystem.c — OS 适配层

路径：`03_Middlewares/FatFs/ffsystem.c`

提供两部分功能：

| 条件 | 功能 | 当前状态 |
|------|------|----------|
| `FF_USE_LFN == 3` | 动态内存分配（`ff_memalloc` / `ff_memfree`） | 未启用 |
| `FF_FS_REENTRANT == 1` | 互斥锁操作（支持 FreeRTOS / uC/OS-II 等） | 未启用 |

当前配置下这两个宏都是 0，`ffsystem.c` 中的代码不会被编译，属于预留代码。

如果后续需要在 FreeRTOS 多任务环境下使用 FatFS，需要：
1. 将 `FF_FS_REENTRANT` 设为 1
2. 在 `ffsystem.c` 中将 `OS_TYPE` 设为 3（FreeRTOS）

---

## 6. 文件清单

```
03_Middlewares/FatFs/
├── diskio.c        ← 移植适配层（桥接 FatFS ↔ BSP）
├── diskio.h        ← 磁盘 I/O 接口定义
├── ff.c            ← FatFS 核心库（不需要修改）
├── ff.h            ← FatFS 核心头文件
├── ffconf.h        ← FatFS 功能配置（需要修改）
├── ffsystem.c      ← OS 适配层（RTOS 互斥锁 + 动态内存）
└── ffunicode.c     ← Unicode 支持

05_BSP/
├── bsp_sd.c        ← SD 卡 BSP 驱动 + SDIO 初始化 + get_fattime
└── bsp_sd.h        ← SD 卡接口定义
```
