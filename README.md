# HC32F448 智能数据采集与告警终端

> 基于小华半导体 HC32F448 开发板的物联网数据采集、阈值告警与 Web 可视化系统

[![Platform](https://img.shields.io/badge/MCU-HC32F448-blue)](https://www.xhsc.com.cn)
[![IDE](https://img.shields.io/badge/IDE-Keil%20MDK-green)](https://www.keil.com/)
[![Backend](https://img.shields.io/badge/Backend-Spring%20Boot-brightgreen)](https://spring.io/projects/spring-boot)
[![Frontend](https://img.shields.io/badge/Frontend-HTML5%2FCSS%2FJS-orange)](https://developer.mozilla.org/)
[![License](https://img.shields.io/badge/License-MIT-lightgrey)](LICENSE)

---

## 📖 项目简介

本项目是一个完整的嵌入式物联网演示系统，使用 **HC32F448 开发板**（ARM Cortex-M4 内核）作为核心，通过板载蓝色电位器模拟传感器输入，实现：

- **ADC 模拟电压采集** 与电压值换算
- **三级阈值告警**：NORMAL（正常）→ WARN（预警）→ ALARM（报警）
- **LED 视觉告警**（通过 TCA9539 GPIO 扩展芯片控制蓝/黄/红 LED）
- **USART 串口通信**：向上位机输出 DATA 协议帧，同时接收控制命令
- **Java 后端**：串口读取、协议解析、数据持久化、REST API
- **Web 前端**：实时数据卡片、电压曲线图、历史数据表、阈值设置、设备控制

## 🔗 系统链路

```
转动电位器
  ↓
HC32F448 ADC 采集 → 电压换算 → 阈值判断 (NORMAL/WARN/ALARM)
  ↓                        ↓
TCA9539 控制 LED 告警    USART2 串口输出 DATA
                              ↓
                         Java 后端解析串口 → 数据持久化
                              ↓
                         REST API → Web 前端实时显示 ← 用户控制命令
```

## 📁 目录结构

```
HC32F448_DataTerminal/
├── MDK/                       # Keil MDK 嵌入式固件工程（可直接编译烧录）
│   ├── source/                #    用户应用代码 (main.c, main.h)
│   ├── driver/                #    HC32F448 外设驱动库
│   ├── common/                #    CMSIS / 系统初始化代码
│   ├── startup_hc32f448.s     #    启动文件
│   └── 2.uvprojx              #    Keil MDK 工程文件
├── backend_frontend/          # Spring Boot 后端 + Web 前端（一体化）
│   ├── pom.xml                #    Maven 项目配置
│   ├── run_backend.bat        #    一键启动脚本
│   └── target/                #    编译产物 (JAR)
├── embedded/                  # 嵌入式代码参考资料
│   ├── main.c                 #    参考 main.c（烧录说明见内）
│   └── main_standalone.c      #    独立版本
├── altium/                    # Altium Designer 原理图工程
│   ├── *.SchDoc               #    分模块原理图
│   ├── HC32F448.SchLib        #    元件库
│   └── *.PrjPcb               #    Altium 工程文件
├── reference_official_full/   # 小华官方完整工程资料
│   ├── *.SchDoc / *.PcbDoc    #    官方原理图 & PCB
│   └── *.pdf                  #    原理图 PDF
├── presentation/              # 项目汇报 PPT
│   └── *.pptx                 #    可编辑 PowerPoint 演示文稿
├── docs/                      # 项目文档
│   ├── serial_protocol.md     #    串口通信协议说明
│   └── system_acceptance_checklist.md  # 系统验收清单
├── tools/                     # 工具（Maven 等）
├── .gitignore
└── README.md
```

## 🚀 快速开始

### 1. 烧录嵌入式固件

1. 使用 **Keil MDK-ARM** 打开 `MDK/2.uvprojx` 工程
2. 编译工程（Project → Build Target）
3. 通过调试器（DAP-Link / J-Link / ST-Link）下载到 HC32F448 开发板
4. 确认开发板跳线配置：
   - **J14**：断开
   - **JP2**：短接
   - **SW5**：USER 模式

### 2. 启动后端 & 前端

进入 `backend_frontend/` 目录，双击运行：

```bash
run_backend.bat
```

或手动启动：

```bash
java -jar target/data-terminal-1.0.0.jar
```

### 3. 打开 Web 界面

浏览器访问：

```
http://localhost:8080
```

### 4. 连接设备 & 测试

1. 在 Web 页面点击 **"刷新端口"**
2. 选择开发板对应的 **COM 口**
3. 波特率保持 **115200**
4. 点击 **"连接"**
5. 点击 **GET** 或 **START** 开始采集
6. 转动开发板上的 **蓝色电位器**，观察：
   - Web 页面实时数据变化（电压值、状态）
   - 电压曲线动态更新
   - 开发板 LED 颜色随告警等级变化（蓝→黄→红）

## 🛠️ 技术栈

| 层级 | 技术 |
|------|------|
| **MCU** | 小华半导体 HC32F448 (ARM Cortex-M4, 200MHz) |
| **嵌入式 IDE** | Keil MDK-ARM v5 |
| **硬件外设** | ADC, USART, GPIO, TCA9539 (I2C GPIO扩展) |
| **后端** | Java 17 + Spring Boot 3 + jSerialComm |
| **前端** | 原生 HTML5 + CSS3 + JavaScript (Chart.js) |
| **硬件设计** | Altium Designer (SchDoc / PcbDoc) |
| **构建工具** | Maven |

## ✨ 已完成功能

### 嵌入式固件 (`MDK/`)
- [x] ADC 多通道模拟电压采集
- [x] 电压值与原始 ADC 值换算
- [x] 三级阈值状态判断（NORMAL / WARN / ALARM）
- [x] TCA9539 GPIO 扩展驱动（I2C 通信）
- [x] LED 告警输出（蓝/黄/红 三级指示）
- [x] USART2 串口 DATA 协议帧输出
- [x] 串口命令解析与响应

### 后端 (`backend_frontend/`)
- [x] 串口端口自动枚举
- [x] 串口连接 / 断开管理
- [x] 后台串口数据持续读取
- [x] DATA 协议帧解析
- [x] 历史数据存储
- [x] RESTful API 接口
- [x] 控制命令下发

### 前端 (`backend_frontend/`)
- [x] 设备连接管理界面
- [x] 实时数据卡片（电压值、状态、阈值）
- [x] 电压实时曲线（Chart.js）
- [x] 历史数据表格
- [x] 阈值在线设置
- [x] 自定义控制命令发送

### Altium 工程 (`altium/` + `reference_official_full/`)
- [x] 最小化项目原理图工程（5 张 SchDoc）
- [x] 小华官方完整原理图 & PCB 工程
- [x] HC32F448 元件库 (SchLib)
- [x] 原理图 PDF

### 文档 & 演示
- [x] 串口通信协议说明
- [x] 系统验收清单
- [x] 汇报 PPT（可编辑）

## 🎯 现场演示顺序

1. 🧩 展示 HC32F448 开发板实物
2. ▶️ 启动后端 `run_backend.bat`
3. 🌐 打开浏览器 `http://localhost:8080`
4. 🔌 选择 COM 口并连接
5. 📡 点击 GET / START 开始采集
6. 🔄 转动蓝色电位器
7. 📊 展示 Web 页面实时数据 & 曲线变化
8. 💡 展示 LED 蓝→黄→红 告警变化
9. 📐 打开 Altium 原理图和 PCB 工程
10. 📑 打开汇报 PPT

## ⚠️ 重要说明

- `.SchDoc` 和 `.PcbDoc` 为 Altium Designer 专有格式，需使用 Altium Designer 打开
- 如需从零绘制 PCB，可在 Altium Designer 中基于本项目的 SCH 和 PcbLib 进行布局布线
- `tools/` 目录下的 Maven 压缩包较大，已通过 `.gitignore` 排除；如需构建后端，请自行下载 Apache Maven 3.9.9+

## 📄 License

MIT License
