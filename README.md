# 蓝桥杯嵌入式系统竞赛模板库（STM32G431RBT6）

## 项目概述

蓝桥杯全国软件和信息技术专业人才大赛 · 嵌入式系统赛项的**竞赛模板库**。工程基于 CT117E 开发板（STM32G431RBT6），提供开箱即用的底层外设与显示驱动，作为比赛现场快速搭建程序的起点。

- 芯片目标：**STM32G431RBT6**（ARM Cortex-M4，带 FPU）
- 开发板：**CT117E 嵌入式竞赛板**
- 开发方式：**STM32CubeMX** 生成初始化 + **Keil MDK** 编译
- 定位：竞赛模板库（非具体赛题实现）

## 包含内容

| 模块 | 说明 |
| --- | --- |
| `bsp/lcd.c` | CT117E 板载 LCD 驱动 |
| `bsp/fonts.h` | LCD 字库 |
| `bsp/i2c_hal.c` | 软件 I2C + EEPROM 读写 |
| `Core/Src/adc.c` | ADC 采集 |
| `Core/Src/tim.c` | 定时器 |
| `Core/Src/usart.c` | 串口 |
| `Core/Src/gpio.c` | GPIO |

## 目录结构

```mermaid
mindmap
  root((蓝桥杯模板))
    Core
      main_c 主程序
      adc tim usart gpio 外设
      stm32g4xx_hal_conf 配置
    bsp
      lcd 显示驱动
      fonts 字库
      i2c_hal 软件 I2C
    Drivers
      STM32G4xx_HAL_Driver
      CMSIS
    MDK-ARM
      Keil 工程
      test_ALL_uvprojx
    test_ALL_ioc CubeMX 配置
```

## 构建与烧录

1. 用 STM32CubeMX 打开 `test_ALL.ioc` 可查看/修改外设配置；
2. 打开 `MDK-ARM/test_ALL.uvprojx`，编译后通过 ST-Link 烧录到 CT117E 开发板。

## 使用说明

- 本工程是**模板/练习工程**，包含对板载 LCD、EEPROM、ADC、定时器、串口等外设的综合测试，可作为赛题开发的骨架。
- 按需删减 `bsp/` 与 `Core/` 中的模块，替换为自己的业务逻辑。

## 补充说明

仓库仅包含源码。`MDK-ARM/test_ALL/`（Keil 编译输出）、CMSIS 预编译库（`DSP/Lib`）与官方示例/测试（`DSP/Examples` 等）已通过 `.gitignore` 排除。
