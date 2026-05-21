
# 振弦采集器固件项目

基于 STM32F103 的物联网振弦采集器固件，支持 4G/MQTT 通信、OTA 空中升级、多通道数据采集等功能。

## 项目概述

本项目是一个工业级物联网设备固件，用于振弦传感器数据采集与远程监控。设备通过 4G 网络连接云端服务器，实现数据实时上报和远程控制。

## 技术架构

### 硬件平台

| 组件 | 型号 | 说明 |
|------|------|------|
| MCU | STM32F103 | 主控制器 |
| 4G模块 | - | 网络通信 |
| RTC | RX8111CE | 外部实时时钟 |
| 振弦采集仪 | VM501 | 数据采集 |
| 存储 | SD卡 | 本地存储 |

### 软件分层架构

```
┌─────────────────────────────────────────────────────┐
│ 应用层 (Applications)                              │
│  - main.c      主入口                               │
│  - report.c    数据上报任务                         │
│  - work.c      工作模式控制任务                     │
│  - listen.c    网络监听任务                         │
├─────────────────────────────────────────────────────┤
│ 协议层 (Protocols)                                 │
│  - mqtt.c      MQTT协议实现                        │
│  - log.c       日志系统                            │
├─────────────────────────────────────────────────────┤
│ 中间件层 (Middlewares)                             │
│  - FreeRTOS    实时操作系统                        │
│  - FatFS       文件系统                            │
│  - cJSON       JSON解析                            │
├─────────────────────────────────────────────────────┤
│ 驱动模块层 (Modules)                               │
│  - drv_net.c   4G模块驱动                          │
│  - drv_rs485.c RS485驱动                          │
│  - drv_vm501.c 振弦采集仪驱动                      │
│  - drv_config.c 配置管理                          │
├─────────────────────────────────────────────────────┤
│ 板级支持包 (BSP)                                   │
│  - bsp_gpio/adc/i2c/uart/flash/power/sd...        │
└─────────────────────────────────────────────────────┘
```

## 核心功能

### 1. 多通道数据采集

- 支持最多 **16通道** 振弦传感器
- 通道类型可配置
- 高精度数据采集

### 2. 工作模式

| 模式 | 描述 | 应用场景 |
|------|------|----------|
| **定时上报** | 按固定周期（默认5分钟）自动唤醒采集上报 | 周期性监测 |
| **休眠模式** | 采集一次后进入低功耗休眠 | 低功耗场景 |

### 3. OTA 空中升级

完整的固件升级流程：
1. 请求升级包信息
2. 分段下载固件
3. CRC32 完整性校验
4. 固件安装与重启

### 4. 通信方式

- **4G网络**（主通信方式）：MQTT协议
- **RS485**（备用方式）：本地通信
- **SD卡存储**：本地日志和数据缓存

### 5. 系统保障

- **硬件看门狗**：系统稳定性保障
- **低功耗设计**：支持停止模式
- **状态指示灯**：4G/485状态指示

## RTOS 任务设计

### 任务架构

| 任务名称 | 优先级 | 栈大小 | 职责 |
|----------|--------|--------|------|
| **Report Task** | 最高 | 2560 | 数据上报、状态发布、休眠控制 |
| **Work Task** | 最低 | 128 | 工作模式调度、定时触发、喂狗 |
| **Listen Task** | 最低 | 2560 | 网络连接检测、MQTT指令解析 |

### 任务间通信

通过 **FreeRTOS Task Notifications** 实现高效通信：

| 通知值 | 含义 |
|--------|------|
| `ReportWorkStatus` | 上报工作状态 |
| `ReportData` | 上报测量数据 |
| `EnterSleep` | 进入休眠模式 |
| `ReportFinished` | 上报完成 |

## MQTT 通信协议

### 主题定义

| 主题 | 方向 | 用途 |
|------|------|------|
| `device/+/status` | 发布 | 设备状态上报 |
| `device/+/data` | 发布 | 测量数据上报 |
| `sys/+/param` | 订阅 | 参数配置 |
| `sys/+/command` | 订阅 | 控制指令 |
| `sys/+/ota` | 订阅 | OTA升级 |

### 消息格式

**设备状态上报：**
```json
{
    "device": "865661071495082",
    "status": "online",
    "version": "vibration-collector-v1.1",
    "signal": -50,
    "mode": 0
}
```

**测量数据上报：**
```json
{
    "device": "865661071495082",
    "timestamp": "2026-05-18 15:30:00",
    "channels": [
        {"ch": 1, "value": 1234.56},
        {"ch": 2, "value": 2345.67}
    ]
}
```

## 文件结构

```
4.26_ProjectCode-application-3/
├── 01_Applications/          # 应用层
│   ├── main.c/h              # 主入口
│   ├── report.c/h            # 上报任务
│   ├── work.c/h              # 工作任务
│   └── listen.c/h            # 监听任务
├── 02_Protocols/             # 协议层
│   ├── mqtt.c/h              # MQTT协议
│   └── log.c/h               # 日志系统
├── 03_Middlewares/           # 中间件
│   ├── FreeRTOS/             # 实时操作系统
│   ├── FatFs/                # 文件系统
│   ├── cJSON/                # JSON解析
│   └── RingBuffer/           # 环形缓冲区
├── 04_Modules/               # 驱动模块
│   ├── drv_net.c/h           # 4G模块
│   ├── drv_rs485.c/h         # RS485
│   ├── drv_vm501.c/h         # VM501振弦采集仪
│   ├── drv_config.c/h        # 配置管理
│   └── drv_rx8111ce.c/h      # RTC
├── 05_BSP/                   # 板级支持包
│   ├── bsp_gpio.c/h          # GPIO
│   ├── bsp_adc.c/h           # ADC
│   ├── bsp_uart.c/h          # UART
│   ├── bsp_i2c.c/h           # I2C
│   ├── bsp_flash.c/h         # Flash
│   ├── bsp_power.c/h         # 电源管理
│   └── bsp_sd.c/h            # SD卡
└── 06_HAL-Driver/            # STM32 HAL驱动
```

## 编译与调试

### 开发环境

- **IDE**: Keil MDK
- **编译器**: ARMCC
- **调试器**: J-Link / ST-Link

### 配置选项

```c
// 编译配置
#ifdef USER_APPLICATION
    #define VERSION "app-vibration-collector-v1.1"  // 应用程序版本
#endif

#ifdef USER_BACKUP
    #define VERSION "backup-vibration-collector-v1.0" // 备份程序版本
#endif
```

## 工作流程

### 上电启动流程

```
1. 系统初始化
   ├─ HAL初始化
   ├─ 时钟配置
   ├─ CRC32表生成
   └─ Flash配置读取

2. 硬件初始化
   ├─ 电源控制 (12V/3.3V)
   ├─ 状态指示灯
   ├─ 看门狗
   ├─ ADC (电源检测)
   └─ 串口初始化

3. 通信模式设置
   ├─ 4G模块初始化 或 RS485初始化
   └─ VM501振弦采集仪初始化

4. 文件系统挂载
   ├─ FATFS挂载
   └─ SD卡文件系统检测

5. FreeRTOS任务创建
   ├─ create_report_task()  (优先级最高)
   ├─ create_work_task()    (优先级最低)
   └─ create_listen_task()  (优先级最低)

6. 启动任务调度器
```

### 定时模式工作流程

```
1. Work Task 检测 RTC 唤醒信号
2. RTC触发 → 发送 ReportData + ReportWorkStatus
3. Report Task 执行数据上报
4. Report Task 发送 ReportFinished 通知
5. Work Task 继续循环，等待下次RTC触发
6. 看门狗喂狗（每2小时）
```

### 休眠模式工作流程

```
1. Work Task 发送 ReportData + ReportWorkStatus
2. Report Task 执行数据上报
3. Report Task 发送 ReportFinished
4. Work Task 等待30秒
5. Work Task 发送 EnterSleep
6. Report Task:
   ├─ 发布 offline 消息
   ├─ 删除 Listen Task
   ├─ 关闭电源 (3.3V/12V)
   └─ 进入停止模式
7. RTC唤醒 → 重新创建 Listen Task → 循环继续
```

## 技术特点

1. **模块化设计**：代码分层清晰，职责明确
2. **配置持久化**：关键参数存储在Flash，掉电不丢失
3. **容错机制**：SD卡文件系统不兼容时自动格式化
4. **内存优化**：cJSON使用FreeRTOS内存管理
5. **详细注释**：代码包含大量中文注释，便于维护

## 版本历史

| 版本 | 日期 | 说明 |
|------|------|------|
| v1.0 | - | 初始版本 |
| v1.1 | - | 新增功能优化 |

## 许可证

MIT License

---

**项目状态**: 开发中

**最后更新**: 2026年5月
