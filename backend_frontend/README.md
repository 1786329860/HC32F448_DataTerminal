# HC32F448 智能数据采集与告警终端 - 后端前端一体化工程

这是完整可运行工程，不是静态 demo。

## 功能

- 枚举电脑串口
- 连接 HC32F448 开发板串口
- 读取嵌入式输出的 `DATA raw=... mv=... level=...`
- 解析并保存历史数据
- 提供 REST API
- 提供 Web 前端页面
- 通过页面发送 `HELP`、`GET`、`START`、`STOP`、`PERIOD`、`THR`、自定义命令

## 运行前提

- JDK 17
- Maven 3.8+
- 开发板已烧录本项目嵌入式程序
- 串口参数：`115200 8N1`

## 运行

```bash
mvn spring-boot:run
```

浏览器打开：

```text
http://localhost:8080
```

## 使用步骤

1. 开发板上电，确认处于 USER 模式。
2. 打开本系统页面。
3. 点击“刷新端口”。
4. 选择开发板对应 COM 口。
5. 波特率保持 `115200`。
6. 点击“连接”。
7. 页面显示已连接后，点击 `GET` 或 `START`。
8. 转动蓝色电位器，观察电压值、曲线、告警等级变化。
9. 修改 warn/alarm 后点击“写入阈值”。

## API

| API | 方法 | 说明 |
|---|---|---|
| `/api/ports` | GET | 列出串口 |
| `/api/serial/connect` | POST | 连接串口 |
| `/api/serial/disconnect` | POST | 断开串口 |
| `/api/status` | GET | 获取设备连接状态 |
| `/api/latest` | GET | 最新一条数据 |
| `/api/history` | GET | 历史数据 |
| `/api/history/clear` | POST | 清空历史 |
| `/api/command` | POST | 发送自定义命令 |
| `/api/threshold` | POST | 写入阈值 |
| `/api/control/start` | POST | 开始周期上报 |
| `/api/control/stop` | POST | 停止周期上报 |

