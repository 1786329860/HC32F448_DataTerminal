package com.hc32f448.terminal.service;

import com.hc32f448.terminal.model.AlarmLevel;
import com.hc32f448.terminal.model.SensorData;
import org.springframework.stereotype.Component;

import java.time.LocalDateTime;
import java.util.HashMap;
import java.util.Map;
import java.util.Optional;

/**
 * 传感器数据解析器
 * 负责将串口接收到的原始文本数据解析为SensorData对象
 * 支持的协议格式：DATA raw=xxx mv=xxx level=xxx warn=xxx alarm=xxx
 */
@Component
public class SensorDataParser {

    /**
     * 解析一行串口数据
     * @param line 串口接收到的一行文本数据
     * @return 解析成功返回包含SensorData的Optional，解析失败返回empty
     */
    public Optional<SensorData> parse(String line) {
        // 如果输入为空，直接返回empty
        if (line == null) {
            return Optional.empty();
        }

        // 去除首尾空格
        String trimmed = line.trim();
        // 检查是否以"DATA "开头，只有数据帧才进行解析
        if (!trimmed.startsWith("DATA ")) {
            return Optional.empty();
        }

        // 创建字段映射表，用于存储解析出的键值对
        Map<String, String> fields = new HashMap<>();
        // 按空白字符分割字符串，得到各个字段
        String[] parts = trimmed.split("\\s+");
        // 遍历每个字段
        for (String part : parts) {
            // 查找等号位置
            int idx = part.indexOf('=');
            // 确保等号不在开头或结尾，有效分隔键和值
            if (idx > 0 && idx < part.length() - 1) {
                // 将等号前的部分作为键，等号后的部分作为值，存入映射表
                fields.put(part.substring(0, idx), part.substring(idx + 1));
            }
        }

        try {
            // 解析ADC原始值，默认值为0
            int raw = Integer.parseInt(fields.getOrDefault("raw", "0"));
            // 解析电压值（毫伏），默认值为0
            int mv = Integer.parseInt(fields.getOrDefault("mv", "0"));
            // 解析告警等级，默认值为NORMAL
            AlarmLevel level = AlarmLevel.valueOf(fields.getOrDefault("level", "NORMAL"));
            // 解析预警阈值，默认值为1800mV
            int warn = Integer.parseInt(fields.getOrDefault("warn", "1800"));
            // 解析报警阈值，默认值为2600mV
            int alarm = Integer.parseInt(fields.getOrDefault("alarm", "2600"));
            // 构建SensorData对象并返回
            // 参数：原始值、电压值、告警等级、预警阈值、报警阈值、当前时间、原始字符串
            return Optional.of(new SensorData(raw, mv, level, warn, alarm, LocalDateTime.now(), trimmed));
        } catch (RuntimeException ex) {
            // 如果解析过程中发生异常（如格式错误、类型转换失败），返回empty
            return Optional.empty();
        }
    }
}