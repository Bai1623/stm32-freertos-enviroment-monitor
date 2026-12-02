# STM32F407 FreeRTOS Keil5 接入说明

## 1. 需要新建的 Keil 分组

| 分组名 | 需要加入的文件 |
| --- | --- |
| `User/APP` | `User/APP` 下全部 `.c` 文件 |
| `Drivers/BSP` | `Drivers/BSP/KEY/key.c`、`Drivers/BSP/ENV/env_monitor.c` |
| `FreeRTOS/Kernel` | `tasks.c`、`queue.c`、`list.c`、`timers.c`、`event_groups.c`、`stream_buffer.c` |
| `FreeRTOS/Portable` | `portable/RVDS/ARM_CM4F/port.c`、`portable/MemMang/heap_4.c` |

## 2. 需要补充的 IncludePath

| 路径 |
| --- |
| `..\..\Middlewares\FreeRTOS\Source\include` |
| `..\..\Middlewares\FreeRTOS\Source\portable\RVDS\ARM_CM4F` |

## 3. FreeRTOS 内核目录建议

| 目录 | 说明 |
| --- | --- |
| `Middlewares/FreeRTOS/Source/include` | 内核头文件 |
| `Middlewares/FreeRTOS/Source/portable/RVDS/ARM_CM4F` | Cortex-M4F 的 Keil 端口层 |
| `Middlewares/FreeRTOS/Source/portable/MemMang` | 内存管理实现 |

## 4. 现有工程建议

| 项目 | 建议 |
| --- | --- |
| 旧 USB Host 相关分组 | 如果这个项目不再做 USB，建议先从 Keil 编译里排除 |
| `User/main.c` | 已切换为 RTOS 入口 |
| `User/stm32f4xx_it.c` | 已切换为 FreeRTOS 中断分发写法 |
| 传感器驱动 | 先用 `Drivers/BSP/ENV/env_monitor.c` 模拟数据占位 |

## 5. 真实传感器替换位置

| 文件 | 替换内容 |
| --- | --- |
| `Drivers/BSP/ENV/env_monitor.c` | 模拟数据替换成 `SHT30/BH1750/ADC` 实际读取 |
| `User/APP/app_task_display.c` | 按你的 LCD 页面需求继续扩展页面 |
| `User/APP/app_task_key.c` | 扩展阈值设置、模式切换等逻辑 |
