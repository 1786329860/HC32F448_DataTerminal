# HC32F448 数据采集与告警终端 - Altium 最小工程

## 直接打开哪个文件

在 Altium Designer 里打开：

```text
HC32F448_DataTerminal_Minimal.PrjPcb
```

这个工程只包含本项目程序用到的核心图纸页：

| 文件 | 用途 |
|---|---|
| `01_TOP_Project_Block.SchDoc` | 官方顶层图 |
| `02_HC32F448_MCU.SchDoc` | HC32F448 主控芯片 |
| `03_ADC_LED_TCA9539.SchDoc` | ADC 电位器、LED、TCA9539 扩展 IO |
| `04_USART2_USB_UART.SchDoc` | USART2 串口通信 |
| `05_POWER_DEBUG.SchDoc` | 电源、下载、调试接口 |
| `HC32F448.SchLib` | HC32F448 原理图库 |

## 为什么不是整块板全部画出来

因为我们的程序只用到了：

- `PC0 / ADC1_CH10`：采集板载电位器模拟电压
- `PC10 / USART2_TX`：串口发送
- `PC11 / USART2_RX`：串口接收
- `PE0 / I2C1_SDA`、`PE1 / I2C1_SCL`：控制 TCA9539
- `PB15`：TCA9539 复位
- TCA9539 的红、黄、蓝 LED 输出
- 电源、SWD/JTAG、USB-UART

所以我们建立的是“本项目最小硬件原理图工程”，不是完整复刻官方开发板。

## 老师问“库”时怎么回答

本项目使用了两类库：

1. 原理图库 `SchLib`
   - 当前工程中有 `HC32F448.SchLib`
   - 用于 HC32F448 MCU 原理图符号

2. PCB 封装库 `PcbLib`
   - 如果老师要求自己画 PCB，需要在 Altium 中新建 `HC32F448_Project.PcbLib`
   - MCU 封装用 `LQFP80, 12x12mm, 0.5mm pitch`
   - 电阻、电容、LED 可用 `0603/0805`
   - 排针可用 `2.54mm Header`

如果老师只要求原理图，当前工程已经可以作为项目原理图打开和查看。

## 程序与原理图对应关系

| 程序代码 | 原理图 |
|---|---|
| `ADC_UNIT CM_ADC1`、`ADC_CH10` | `03_ADC_LED_TCA9539.SchDoc` |
| `USART2 PC10/PC11` | `04_USART2_USB_UART.SchDoc` |
| `BSP_LED_On/Off` | `03_ADC_LED_TCA9539.SchDoc` |
| `BSP_IO_Init`、`TCA9539` | `03_ADC_LED_TCA9539.SchDoc` |
| `BSP_CLK_Init`、电源调试 | `05_POWER_DEBUG.SchDoc` |

