# 串口通信协议

## 串口参数

```text
115200, 8N1
```

## 开发板输出

```text
DATA raw=2310 mv=1861 level=WARN warn=1800 alarm=2600
```

## 字段说明

| 字段 | 含义 |
|---|---|
| `raw` | ADC 原始值，范围 0~4095 |
| `mv` | 换算后的电压值，单位 mV |
| `level` | 告警等级：NORMAL、WARN、ALARM |
| `warn` | 预警阈值，单位 mV |
| `alarm` | 报警阈值，单位 mV |

## 支持命令

| 命令 | 作用 |
|---|---|
| `HELP` | 打印帮助 |
| `GET` | 立即采集并输出一次 |
| `START` | 开启周期上报 |
| `STOP` | 停止周期上报 |
| `PERIOD 1000` | 设置上报周期，单位 ms |
| `THR 1800 2600` | 设置预警和报警阈值 |
| `LED R ON` | 手动打开红灯 |
| `LED ALL OFF` | 关闭全部 LED |

