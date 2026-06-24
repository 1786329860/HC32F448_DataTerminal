# HC32F448 智能数据采集与告警终端 - 完整交付包

## 1. 本项目是什么

本项目是一个基于 HC32F448 开发板的智能数据采集与告警终端。

系统使用开发板上的蓝色电位器模拟传感器输入，HC32F448 通过 ADC 采集模拟电压，计算出电压值，并根据阈值判断当前状态：

- `NORMAL`：正常
- `WARN`：预警
- `ALARM`：报警

开发板通过 LED 和串口输出告警结果；Java 后端读取串口数据并提供 API；Web 前端显示实时数据、历史曲线、告警状态，并能向开发板发送控制命令。

## 2. 完整系统链路

```text
转动电位器
  -> HC32F448 ADC采集
  -> 阈值判断 NORMAL/WARN/ALARM
  -> TCA9539 控制 LED
  -> USART2 输出 DATA
  -> Java 后端解析串口
  -> Web 前端实时显示
```

## 3. 目录说明

| 目录 | 作用 |
|---|---|
| `backend_frontend` | 完整 Spring Boot 后端 + Web 前端，一体化可运行 |
| `embedded` | 嵌入式 `main.c` 和烧录说明 |
| `altium` | 本项目最小 Altium 工程，包含可打开 SchDoc 和 SchLib |
| `reference_official_full` | 小华官方完整 SchDoc、PcbDoc、PDF、SchLib |
| `presentation` | 可编辑 PowerPoint 汇报 PPT |
| `docs` | 串口协议、验收清单等文档 |

## 4. 如何运行完整系统

### 4.1 烧录开发板

1. 解压官方 `HC32F448_DDL_Rev1.3.0`。
2. 打开官方例程：

```text
projects/ev_hc32f448_lqfp80/examples/adc/adc_base
```

3. 用 `embedded/main.c` 覆盖官方例程 `source/main.c`。
4. 用 Keil 打开 `MDK` 工程。
5. 编译并下载。
6. 开发板跳线：

```text
J14 断开
JP2 短接
SW5 USER 模式
```

### 4.2 启动后端和前端

进入：

```text
backend_frontend
```

双击或运行：

```text
run_backend.bat
```

浏览器打开：

```text
http://localhost:8080
```

### 4.3 连接开发板

1. 点击页面中的“刷新端口”。
2. 选择开发板对应 COM 口。
3. 波特率保持 `115200`。
4. 点击“连接”。
5. 点击 `GET` 或 `START`。
6. 转动蓝色电位器，观察页面和 LED 变化。

## 5. 已完成内容

### 嵌入式

- ADC 采集
- 电压换算
- 阈值判断
- LED 告警
- 串口输出
- 串口命令解析

### 后端

- 串口端口枚举
- 串口连接/断开
- 串口后台读取
- DATA 协议解析
- 历史数据保存
- REST API
- 命令下发

### 前端

- 设备连接
- 实时数据卡片
- 电压曲线
- 历史数据表
- 阈值设置
- 控制命令发送

### Altium

- 可打开最小工程
- 可打开官方完整工程资料
- HC32F448 SchLib
- 官方 PcbDoc
- 原理图 PDF

### PPT

- 可编辑 PPTX
- 已通过 LibreOffice 转 PDF 检查

## 6. 重要说明

`.SchDoc` 和 `.PcbDoc` 是 Altium Designer 私有工程格式，不能像普通文本一样可靠手写生成。本交付包采用小华官方真实可打开工程文件，并按本项目使用模块整理成最小工程；这比生成一个可能打不开的伪 Altium 文件更可靠。

如果老师要求完全从零手画新 PCB，需要在 Altium Designer GUI 中基于本项目 SCH 和 PcbLib 进行人工布局布线。

## 7. 现场演示顺序

1. 展示开发板实物。
2. 启动后端 `run_backend.bat`。
3. 打开 `http://localhost:8080`。
4. 连接 COM 口。
5. 点击 `GET` 或 `START`。
6. 转动电位器。
7. 展示页面实时数据变化。
8. 展示 LED 蓝/黄/红告警变化。
9. 展示 Altium 原理图和 PCB。
10. 打开 PPT 汇报。

