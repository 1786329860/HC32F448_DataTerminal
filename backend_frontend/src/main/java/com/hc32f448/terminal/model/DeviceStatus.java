package com.hc32f448.terminal.model;

public record DeviceStatus(
        boolean connected,
        String portName,
        int baudRate,
        long receivedLines,
        String lastError
) {
}
