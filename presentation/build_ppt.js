const pptxgen = require("pptxgenjs");
const path = require("path");

const pptx = new pptxgen();
pptx.layout = "LAYOUT_WIDE";
pptx.author = "HC32F448 Project Team";
pptx.subject = "HC32F448 intelligent data acquisition and alarm terminal";
pptx.title = "HC32F448 智能数据采集与告警终端";
pptx.company = "Student Project";
pptx.lang = "zh-CN";
pptx.theme = {
  headFontFace: "Microsoft YaHei",
  bodyFontFace: "Microsoft YaHei",
  lang: "zh-CN",
};

const C = {
  navy: "174A7C",
  dark: "17212F",
  muted: "64748B",
  line: "D8E1EC",
  bg: "F4F7FB",
  ok: "0F766E",
  warn: "B7791F",
  alarm: "B91C1C",
  white: "FFFFFF",
};

function title(slide, text, subtitle) {
  slide.background = { color: C.bg };
  slide.addText(text, { x: 0.55, y: 0.35, w: 12.2, h: 0.42, fontSize: 22, bold: true, color: C.navy, margin: 0 });
  if (subtitle) {
    slide.addText(subtitle, { x: 0.58, y: 0.85, w: 12, h: 0.25, fontSize: 9.5, color: C.muted, margin: 0 });
  }
  slide.addShape(pptx.ShapeType.line, { x: 0.55, y: 1.18, w: 12.2, h: 0, line: { color: C.line, width: 1 } });
}

function bullet(slide, items, x, y, w, h, size = 15) {
  slide.addText(items.map(t => ({ text: t, options: { bullet: { type: "ul" } } })), {
    x, y, w, h, fontSize: size, color: C.dark, breakLine: false, fit: "shrink",
    paraSpaceAfterPt: 8,
  });
}

function card(slide, x, y, w, h, head, body, color = C.navy) {
  slide.addShape(pptx.ShapeType.roundRect, {
    x, y, w, h,
    rectRadius: 0.08,
    fill: { color: C.white },
    line: { color: C.line, width: 1 },
  });
  slide.addText(head, { x: x + 0.18, y: y + 0.16, w: w - 0.36, h: 0.25, fontSize: 12, bold: true, color });
  slide.addText(body, { x: x + 0.18, y: y + 0.52, w: w - 0.36, h: h - 0.65, fontSize: 10.5, color: C.dark, fit: "shrink", breakLine: false });
}

function section(label) {
  const s = pptx.addSlide();
  s.background = { color: C.navy };
  s.addText(label, { x: 0.8, y: 2.7, w: 12, h: 0.7, fontSize: 30, bold: true, color: C.white, align: "center" });
  return s;
}

let s = pptx.addSlide();
s.background = { color: C.navy };
s.addText("HC32F448 智能数据采集与告警终端", { x: 0.7, y: 1.7, w: 12, h: 0.7, fontSize: 30, bold: true, color: C.white, align: "center" });
s.addText("数据采集 · 阈值告警 · 串口通信 · Java 后端 · Web 可视化 · Altium 硬件设计", { x: 1.1, y: 2.55, w: 11.2, h: 0.35, fontSize: 15, color: "DDEBFA", align: "center" });
s.addText("大三实习项目 / HC32F448 MCU 开发板", { x: 1.1, y: 3.1, w: 11.2, h: 0.3, fontSize: 12, color: "BFD7F0", align: "center" });

s = pptx.addSlide();
title(s, "1. 项目到底是什么", "用开发板采集传感器数据，并在异常时告警，同时上传到电脑端页面显示");
bullet(s, [
  "用板载电位器模拟传感器输入，产生 0~3.3V 模拟电压",
  "HC32F448 通过 ADC 采集电压，并换算为 mV",
  "程序根据 warn/alarm 阈值判断 NORMAL、WARN、ALARM",
  "LED、串口、Java 后端、Web 前端共同展示数据和告警",
], 0.8, 1.55, 6.1, 4.6, 16);
card(s, 7.2, 1.55, 5.2, 1.1, "真实产品类比", "环境监测终端、设备状态监测终端、工业数据采集终端。");
card(s, 7.2, 2.95, 5.2, 1.1, "为什么用电位器", "第一次接触嵌入式时，电位器最稳定，能先验证采集、换算、阈值、告警全流程。");
card(s, 7.2, 4.35, 5.2, 1.1, "后续升级", "可替换为温湿度、光照、烟雾、电压、电流等真实传感器。");

s = pptx.addSlide();
title(s, "2. 系统功能闭环", "从硬件采集到前端可视化的完整链路");
const steps = [
  ["开发板", "HC32F448 初始化 ADC、USART2、I2C 和 LED"],
  ["采集", "PC0 / ADC1_CH10 读取电位器模拟电压"],
  ["判断", "mv 与 warn/alarm 比较得到告警等级"],
  ["告警", "TCA9539 控制蓝/黄/红 LED"],
  ["通信", "USART2 输出 DATA 文本协议"],
  ["展示", "Java 后端解析，Web 前端显示"],
];
steps.forEach((v, i) => card(s, 0.6 + (i % 3) * 4.25, 1.55 + Math.floor(i / 3) * 1.8, 3.75, 1.25, v[0], v[1]));

s = pptx.addSlide();
title(s, "3. 10 人分工", "PPT 汇报 1 人，产品原型 + UI 设计 2 人");
const rows = [
  ["原理图/库/SCH", "2人", "主控、电源、ADC、USART、TCA9539、LED"],
  ["PCB", "1人", "封装、布局布线、DRC、3D图"],
  ["产品原型 + UI", "2人", "需求流程、低保真、高保真、视觉规范"],
  ["前端", "1人", "实时数据、曲线、阈值、告警页面"],
  ["Java 后端", "1人", "串口读取、解析、API、历史数据"],
  ["嵌入式", "2人", "ADC、LED、USART、命令协议、烧录联调"],
  ["PPT 汇报", "1人", "PPT、讲稿、演示流程、素材整合"],
];
s.addTable([["模块", "人数", "职责"], ...rows], {
  x: 0.7, y: 1.45, w: 11.9, h: 4.8,
  border: { color: C.line, pt: 1 },
  fill: { color: C.white },
  color: C.dark,
  fontSize: 11,
  autoFit: false,
  margin: 0.08,
  valign: "mid",
});

section("硬件与嵌入式");

s = pptx.addSlide();
title(s, "4. 硬件设计", "基于项目实际使用模块整理 Altium 工程");
card(s, 0.7, 1.45, 3.8, 1.2, "主控", "HC32F448MCTI / Cortex-M4 / LQFP80");
card(s, 4.8, 1.45, 3.8, 1.2, "ADC", "PC0 / ADC1_CH10 连接板载电位器");
card(s, 8.9, 1.45, 3.8, 1.2, "串口", "USART2: PC10 TX, PC11 RX");
card(s, 0.7, 3.05, 3.8, 1.2, "LED", "TCA9539 扩展 IO 控制红黄蓝 LED");
card(s, 4.8, 3.05, 3.8, 1.2, "I2C", "PE0 SDA, PE1 SCL 控制 TCA9539");
card(s, 8.9, 3.05, 3.8, 1.2, "下载调试", "SWD/JTAG + 3.3V + GND");

s = pptx.addSlide();
title(s, "5. 嵌入式实现", "开发板真实运行的核心逻辑");
bullet(s, [
  "初始化 BSP、ADC、USART2、TCA9539 LED",
  "定时读取 ADC1_CH10，换算为 mV",
  "根据 warn/alarm 阈值判断 NORMAL/WARN/ALARM",
  "通过 LED 显示告警等级",
  "通过串口输出 DATA 行，并接收控制命令",
], 0.75, 1.45, 6.2, 4.7, 15);
card(s, 7.2, 1.45, 5.1, 1.0, "输出协议", "DATA raw=2310 mv=1861 level=WARN warn=1800 alarm=2600");
card(s, 7.2, 2.75, 5.1, 1.0, "控制命令", "HELP / GET / START / STOP / PERIOD / THR / LED");
card(s, 7.2, 4.05, 5.1, 1.0, "演示动作", "转动电位器，串口数据和 LED 状态同步变化");

section("软件系统");

s = pptx.addSlide();
title(s, "6. Java 后端", "完整可运行 Spring Boot + 串口读取服务");
bullet(s, [
  "使用 jSerialComm 枚举和连接 COM 口",
  "后台线程读取开发板串口输出",
  "解析 DATA 文本为结构化 SensorData",
  "保存历史数据，提供 REST API 给前端",
  "支持向开发板发送阈值、启停、自定义命令",
], 0.75, 1.45, 6.1, 4.5, 15);
card(s, 7.1, 1.45, 5.3, 3.6, "核心 API", "/api/ports\n/api/serial/connect\n/api/latest\n/api/history\n/api/threshold\n/api/command");

s = pptx.addSlide();
title(s, "7. 前端可视化", "浏览器直接打开 http://localhost:8080");
card(s, 0.7, 1.45, 3.8, 1.2, "设备连接", "刷新串口、选择 COM、连接/断开");
card(s, 4.8, 1.45, 3.8, 1.2, "实时数据", "电压 mv、ADC raw、告警等级、更新时间");
card(s, 8.9, 1.45, 3.8, 1.2, "曲线", "展示最近历史数据的电压变化");
card(s, 0.7, 3.05, 3.8, 1.2, "阈值设置", "写入 warn/alarm 到开发板");
card(s, 4.8, 3.05, 3.8, 1.2, "控制命令", "HELP、GET、START、STOP、PERIOD");
card(s, 8.9, 3.05, 3.8, 1.2, "历史记录", "时间、raw、mv、level、warn、alarm");

s = pptx.addSlide();
title(s, "8. UI 产品设计", "把工程功能包装成可理解的产品");
bullet(s, [
  "产品名：智能数据采集与告警终端",
  "目标用户：实验人员、老师、设备维护人员",
  "页面：首页仪表盘、实时曲线、阈值设置、告警记录、设备状态",
  "颜色：NORMAL 蓝/绿，WARN 黄，ALARM 红",
  "交互：连接设备、查看数据、调整阈值、定位告警",
], 0.75, 1.45, 11.5, 4.5, 15);

section("联调与汇报");

s = pptx.addSlide();
title(s, "9. 现场演示流程", "必须展示完整链路，而不是只讲 PPT");
bullet(s, [
  "展示开发板和 Altium 原理图",
  "启动后端，打开 http://localhost:8080",
  "选择开发板 COM 口并连接",
  "发送 GET/START，串口数据进入后端",
  "转动电位器，前端电压和曲线变化",
  "修改阈值，观察 WARN/ALARM 与 LED 变化",
  "总结硬件、嵌入式、后端、前端、UI、PCB 成果",
], 0.8, 1.45, 11.5, 4.8, 16);

s = pptx.addSlide();
title(s, "10. 问题与解决", "第一次接触项目时最容易踩的点");
const problems = [
  ["串口无数据", "检查 COM 口、115200 8N1、驱动、USB 线"],
  ["ADC 不变化", "确认使用 PC0 / ADC1_CH10，转动板载蓝色电位器"],
  ["LED 不亮", "注意 LED 通过 TCA9539 控制，不是 MCU 直连"],
  ["前后端不通", "先确认 /api/status，再连接串口，再看 /api/latest"],
  ["Altium 文件", "使用官方可打开 SchDoc/PcbDoc，不手写伪二进制文件"],
];
problems.forEach((p, i) => card(s, 0.75 + (i % 2) * 5.9, 1.35 + Math.floor(i / 2) * 1.35, 5.4, 0.95, p[0], p[1], i === 4 ? C.alarm : C.navy));

s = pptx.addSlide();
title(s, "11. 最终成果", "可运行、可打开、可演示、可汇报");
bullet(s, [
  "完整 Spring Boot + 前端一体化工程，已本地启动验证",
  "完整嵌入式 main.c，基于官方 DDL adc_base 例程替换运行",
  "可直接打开的 Altium SchDoc / SchLib / PcbDoc / PDF",
  "串口协议、验收清单、运行说明完整",
  "PPT 和文档可用于课堂汇报",
], 0.8, 1.45, 11.5, 4.8, 17);

s = pptx.addSlide();
s.background = { color: C.navy };
s.addText("谢谢", { x: 0.8, y: 2.5, w: 12, h: 0.7, fontSize: 34, bold: true, color: C.white, align: "center" });
s.addText("现场演示：开发板 -> 后端 -> 前端 -> Altium -> 汇报", { x: 1, y: 3.3, w: 11.4, h: 0.35, fontSize: 15, color: "DDEBFA", align: "center" });

pptx.writeFile({ fileName: path.join(__dirname, "HC32F448_智能数据采集与告警终端_汇报PPT.pptx") });
