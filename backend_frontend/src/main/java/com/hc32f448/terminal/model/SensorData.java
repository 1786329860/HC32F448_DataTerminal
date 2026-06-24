package com.hc32f448.terminal.model;

import java.time.LocalDateTime;

public record SensorData(
        int raw,
        int mv,
        AlarmLevel level,
        int warn,
        int alarm,
        LocalDateTime time,
        String sourceLine
) {
}
