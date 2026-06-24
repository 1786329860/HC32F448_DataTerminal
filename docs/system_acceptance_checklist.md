# 系统验收清单

## 嵌入式

- [ ] Keil 编译成功
- [ ] 程序能烧录到开发板
- [ ] 串口 `HELP` 有响应
- [ ] `GET` 能输出 `DATA`
- [ ] 转动电位器，`raw` 和 `mv` 变化
- [ ] 蓝/黄/红 LED 对应 NORMAL/WARN/ALARM

## 后端

- [ ] `run_backend.bat` 能启动
- [ ] 浏览器能打开 `http://localhost:8080`
- [ ] `/api/status` 能返回状态
- [ ] 页面能列出串口
- [ ] 连接开发板串口成功
- [ ] `/api/latest` 能返回开发板数据

## 前端

- [ ] 首页能显示连接状态
- [ ] 能显示实时电压
- [ ] 能显示 ADC raw
- [ ] 能显示告警等级
- [ ] 曲线能随数据变化
- [ ] 历史数据表能更新
- [ ] 能发送阈值和控制命令

## Altium

- [ ] Altium 能打开 `.PrjPcb`
- [ ] 能打开 `.SchDoc`
- [ ] 能打开 `.PcbDoc`
- [ ] 能查看 `HC32F448.SchLib`
- [ ] 能输出原理图或截图

