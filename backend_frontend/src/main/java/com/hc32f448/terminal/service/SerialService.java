package com.hc32f448.terminal.service;

import com.fazecast.jSerialComm.SerialPort;
import com.hc32f448.terminal.model.DeviceStatus;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Service;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicLong;

/**
 * 串口通信服务类
 * 负责与HC32F448单片机进行串口数据交互，包括连接管理、数据读取和命令发送
 */
@Service
public class SerialService {
    /** 传感器数据解析器，用于将串口原始数据解析为SensorData对象 */
    private final SensorDataParser parser;
    /** 传感器数据存储，用于保存解析后的历史数据 */
    private final SensorDataStore store;
    /** 默认波特率，从配置文件读取，默认为115200 */
    private final int defaultBaudRate;
    /** 单线程线程池，用于执行串口数据读取任务，保证数据顺序性 */
    private final ExecutorService executor = Executors.newSingleThreadExecutor();
    /** 线程安全的运行状态标志，用于控制读取循环的启停 */
    private final AtomicBoolean running = new AtomicBoolean(false);
    /** 线程安全的已接收行数计数器，用于统计串口接收的数据量 */
    private final AtomicLong receivedLines = new AtomicLong(0);

    /** 当前打开的串口对象 */
    private SerialPort serialPort;
    /** 读取任务的Future对象，用于在断开连接时取消读取任务 */
    private Future<?> readerTask;
    /** 最后一次错误信息，用于记录串口操作过程中的异常 */
    private String lastError = "";

    /**
     * 构造函数，通过Spring依赖注入获取数据解析器和数据存储实例
     * @param parser 传感器数据解析器
     * @param store 传感器数据存储
     * @param defaultBaudRate 默认波特率，从配置文件hc32.serial.default-baud-rate读取
     */
    public SerialService(SensorDataParser parser,
                         SensorDataStore store,
                         @Value("${hc32.serial.default-baud-rate:115200}") int defaultBaudRate) {
        this.parser = parser;
        this.store = store;
        this.defaultBaudRate = defaultBaudRate;
    }

    /**
     * 获取系统中所有可用的串口列表
     * @return 串口信息列表，包含系统端口名、描述性端口名和端口描述
     */
    public List<Map<String, String>> listPorts() {
        // 获取所有可用串口，转换为包含端口信息的Map列表
        return Arrays.stream(SerialPort.getCommPorts())
                .map(port -> Map.of(
                        "systemPortName", port.getSystemPortName(),      // 系统端口名，如COM3
                        "descriptivePortName", port.getDescriptivePortName(),  // 描述性端口名
                        "portDescription", port.getPortDescription()    // 端口描述
                ))
                .toList();
    }

    /**
     * 连接到指定的串口
     * @param portName 串口名称，如COM3
     * @param baudRate 波特率，可为null，为null时使用默认波特率
     * @return 设备状态对象，包含连接状态信息
     */
    public synchronized DeviceStatus connect(String portName, Integer baudRate) {
        // 先断开之前的连接，确保状态干净
        disconnect();

        // 确定波特率：如果传入的baudRate为null，则使用默认波特率
        int resolvedBaudRate = baudRate == null ? defaultBaudRate : baudRate;
        // 根据端口名称获取串口对象
        serialPort = SerialPort.getCommPort(portName);
        // 设置串口通信参数：波特率
        serialPort.setBaudRate(resolvedBaudRate);
        // 设置数据位：8位
        serialPort.setNumDataBits(8);
        // 设置停止位：1位
        serialPort.setNumStopBits(SerialPort.ONE_STOP_BIT);
        // 设置校验位：无校验
        serialPort.setParity(SerialPort.NO_PARITY);
        // 设置超时时间：读阻塞超时1000ms，写超时1000ms
        serialPort.setComPortTimeouts(SerialPort.TIMEOUT_READ_BLOCKING, 1000, 1000);

        // 尝试打开串口
        if (!serialPort.openPort()) {
            // 打开失败，记录错误信息
            lastError = "Failed to open serial port: " + portName;
            serialPort = null;
            // 返回当前状态（未连接）
            return status();
        }

        // 打开成功，设置运行标志为true
        running.set(true);
        // 清空之前的错误信息
        lastError = "";
        // 提交数据读取任务到线程池
        readerTask = executor.submit(this::readLoop);
        try {
            // 发送START命令，启动单片机的数据采集
            sendCommand("START");
            // 发送PERIOD命令，设置数据采集周期为100ms
            sendCommand("PERIOD 100");
        } catch (IOException ex) {
            // 命令发送失败，记录错误信息（但连接仍然保持）
            lastError = "Connected, but failed to send START: " + ex.getMessage();
        }
        // 返回当前状态（已连接）
        return status();
    }

    /**
     * 断开串口连接
     * @return 设备状态对象，包含断开后的状态信息
     */
    public synchronized DeviceStatus disconnect() {
        // 设置运行标志为false，通知读取线程退出循环
        running.set(false);

        // 如果读取任务存在，取消任务
        if (readerTask != null) {
            readerTask.cancel(true);
            readerTask = null;
        }

        // 如果串口对象存在，关闭串口
        if (serialPort != null) {
            serialPort.closePort();
            serialPort = null;
        }

        // 返回当前状态（未连接）
        return status();
    }

    /**
     * 获取当前设备状态
     * @return 设备状态对象，包含连接状态、端口名、波特率、接收行数和错误信息
     */
    public synchronized DeviceStatus status() {
        // 判断当前是否已连接：串口对象不为空且已打开
        boolean connected = serialPort != null && serialPort.isOpen();
        // 构建并返回DeviceStatus对象
        return new DeviceStatus(
                connected,                                    // 是否连接
                connected ? serialPort.getSystemPortName() : "",  // 端口名称
                connected ? serialPort.getBaudRate() : defaultBaudRate,  // 波特率
                receivedLines.get(),                          // 已接收的行数
                lastError                                     // 最后一次错误信息
        );
    }

    /**
     * 向串口发送命令
     * @param command 命令字符串
     * @throws IOException 当串口未连接时抛出异常
     */
    public synchronized void sendCommand(String command) throws IOException {
        // 检查串口是否已连接
        if (serialPort == null || !serialPort.isOpen()) {
            throw new IOException("Serial port is not connected.");
        }
        // 规范化命令：去除首尾空格并添加回车换行符
        String normalized = command.trim() + "\r\n";
        // 获取串口输出流
        OutputStream out = serialPort.getOutputStream();
        // 将命令转换为ASCII字节并写入输出流
        out.write(normalized.getBytes(StandardCharsets.US_ASCII));
        // 刷新输出流，确保命令立即发送
        out.flush();
    }

    /**
     * 处理一行串口数据
     * @param line 串口接收到的一行数据
     */
    private void handleLine(String line) {
        // 去除首尾空格，如果输入为null则置为空字符串
        String trimmed = line == null ? "" : line.trim();
        // 如果为空行，直接返回不处理
        if (trimmed.isEmpty()) {
            return;
        }
        // 已接收行数加1
        receivedLines.incrementAndGet();
        // 使用解析器解析数据，如果解析成功则添加到数据存储中
        parser.parse(trimmed).ifPresent(store::add);
    }

    /**
     * 串口数据读取循环，在独立线程中运行
     */
    private void readLoop() {
        // 使用try-with-resources自动关闭输入流
        try (InputStream in = serialPort.getInputStream()) {
            // 128字节的缓冲区，用于暂存从串口读取的数据
            byte[] buffer = new byte[128];
            // 行缓冲区，用于拼接不完整的行数据
            StringBuilder line = new StringBuilder(128);
            // 循环读取数据：条件为运行标志为true且串口不为空且已打开
            while (running.get() && serialPort != null && serialPort.isOpen()) {
                // 从串口输入流读取数据到缓冲区，返回实际读取的字节数
                int count = in.read(buffer);
                // 如果读取失败（返回0或负数），继续下一次循环
                if (count <= 0) {
                    continue;
                }

                // 逐个字节处理读取到的数据
                for (int i = 0; i < count; i++) {
                    // 将字节转换为字符（& 0xFF防止符号扩展）
                    char ch = (char) (buffer[i] & 0xFF);
                    // 如果遇到换行符或回车符
                    if (ch == '\r' || ch == '\n') {
                        // 处理当前积累的行数据
                        handleLine(line.toString());
                        // 清空行缓冲区，准备接收下一行
                        line.setLength(0);
                    } else if (ch >= 0x20 && ch <= 0x7E) {
                        // 如果是可打印的ASCII字符（空格到波浪号）
                        // 检查行缓冲区长度，防止缓冲区溢出
                        if (line.length() < 256) {
                            // 将字符添加到行缓冲区
                            line.append(ch);
                        } else {
                            // 如果超过256字节，认为是异常数据，清空缓冲区
                            line.setLength(0);
                        }
                    }
                    // 其他不可打印字符（如控制字符）直接忽略
                }
            }
        } catch (Exception ex) {
            // 如果在正常运行过程中发生异常，记录错误信息
            // 如果是因为断开连接导致的异常（running为false），则不记录错误
            if (running.get()) {
                lastError = ex.getMessage();
            }
        } finally {
            // 无论如何，退出循环后设置运行标志为false
            running.set(false);
        }
    }
}