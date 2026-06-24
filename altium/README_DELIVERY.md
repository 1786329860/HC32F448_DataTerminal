# Altium 交付说明

## 可直接打开的文件

在 Altium Designer 中打开：

```text
HC32F448_DataTerminal_Minimal.PrjPcb
```

如果工程文件没有自动加载，也可以直接打开以下文件：

- `01_TOP_Project_Block.SchDoc`
- `02_HC32F448_MCU.SchDoc`
- `03_ADC_LED_TCA9539.SchDoc`
- `04_USART2_USB_UART.SchDoc`
- `05_POWER_DEBUG.SchDoc`
- `HC32F448.SchLib`
- `Official_Reference_Schematic.pdf`

## 说明

`.SchDoc`、`.PcbDoc` 是 Altium Designer 的私有工程文件格式。为了保证文件可以直接打开，本交付包使用小华官方开发板设计文件，并整理成和本项目代码对应的最小 Altium 工程。

本项目代码实际使用：

| 功能 | 硬件 |
|---|---|
| ADC 采集 | `PC0 / ADC1_CH10` |
| 串口通信 | `PC10 USART2_TX`、`PC11 USART2_RX` |
| LED 告警 | TCA9539 扩展 IO 控制红/黄/蓝 LED |
| I2C 控制 | `PE0 SDA`、`PE1 SCL` |
| 扩展 IO 复位 | `PB15` |
| 电源/下载 | 3.3V、GND、SWD/JTAG |

## 为什么不是手写一个新的 SchDoc

手写或拼接 Altium 二进制 `.SchDoc/.PcbDoc` 容易生成打不开或不完整的文件。老师要求的是 Altium Designer 能打开、能检查、能截图、能说明的工程，因此本交付包采用官方真实文件，并按本项目需求做了整理。

## PCB

完整官方 PCB 文件在原始官方资料中，本项目最小包主要保留 SCH 和库。如果老师要求检查 PCB，可打开官方完整包中的：

```text
EV_F448_LQ80_Rev1.0.PcbDoc
```

对应位置：

```text
../reference_official_full/EV_F448_LQ80_Rev1.0.PcbDoc
```

