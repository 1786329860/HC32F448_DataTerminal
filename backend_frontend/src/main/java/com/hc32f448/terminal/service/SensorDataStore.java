package com.hc32f448.terminal.service;

import com.hc32f448.terminal.model.SensorData;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Service;

import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/**
 * 传感器数据存储服务
 * 负责管理传感器历史数据，提供数据的添加、查询和清除功能
 * 使用内存存储，采用定长队列策略，自动淘汰最旧的数据
 */
@Service
public class SensorDataStore {
    /** 最大存储数量，从配置文件读取，默认为1000条 */
    private final int maxSize;
    /** 历史数据列表，用于存储传感器数据 */
    private final List<SensorData> history = new ArrayList<>();

    /**
     * 构造函数
     * @param maxSize 最大存储数量，从配置文件hc32.history.max-size读取
     */
    public SensorDataStore(@Value("${hc32.history.max-size:1000}") int maxSize) {
        this.maxSize = maxSize;
    }

    /**
     * 添加一条传感器数据
     * @param data 传感器数据对象
     */
    public synchronized void add(SensorData data) {
        // 将数据添加到列表末尾
        history.add(data);
        // 检查列表大小是否超过最大限制
        // 如果超过，循环删除最前面的元素（最旧的数据），直到列表大小不超过maxSize
        while (history.size() > maxSize) {
            history.remove(0);
        }
    }

    /**
     * 获取最新的一条传感器数据
     * @return 包含最新数据的Optional，如果列表为空则返回empty
     */
    public synchronized Optional<SensorData> latest() {
        // 检查列表是否为空
        if (history.isEmpty()) {
            return Optional.empty();
        }
        // 返回列表最后一个元素（最新的数据）
        return Optional.of(history.get(history.size() - 1));
    }

    /**
     * 获取所有历史数据
     * @return 历史数据的副本列表，防止外部修改内部数据
     */
    public synchronized List<SensorData> history() {
        // 返回列表的不可变副本，确保线程安全
        return List.copyOf(history);
    }

    /**
     * 清除所有历史数据
     */
    public synchronized void clear() {
        // 清空历史数据列表
        history.clear();
    }
}