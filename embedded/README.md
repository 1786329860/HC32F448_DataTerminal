# 嵌入式工程交付说明

## 交付内容

- `main.c`：完整嵌入式主程序
- 串口协议：见 `../docs/serial_protocol.md`

## 使用方式

1. 下载并解压小华官方 `HC32F448_DDL_Rev1.3.0`。
2. 打开官方例程：

```text
projects/ev_hc32f448_lqfp80/examples/adc/adc_base
```

3. 将本目录 `main.c` 覆盖官方例程：

```text
source/main.c
```

4. 用 Keil 打开该例程的 `MDK` 工程。
5. 编译并下载到 HC32F448 开发板。
6. 串口参数设置为：

```text
115200, 8 data bits, no parity, 1 stop bit
```

## 开发板跳线

根据你们前面整理的卡片说明：

- `J14`：断开
- `JP2`：短接
- `SW5`：拨至 USER 模式

## 功能

- ADC 采集：`PC0 / ADC1_CH10`
- 串口：`USART2 TX PC10`，`USART2 RX PC11`
- LED：通过 TCA9539 扩展 IO 控制
- 告警：NORMAL / WARN / ALARM

## 上电验证

1. 打开串口助手。
2. 发送 `HELP`，应返回命令说明。
3. 发送 `GET`，应返回一条 `DATA raw=... mv=... level=...`。
4. 转动蓝色电位器，`raw` 和 `mv` 应变化。
5. 修改阈值后 LED 状态应变化。

