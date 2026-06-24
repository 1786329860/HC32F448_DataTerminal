package com.hc32f448.terminal.dto;

import jakarta.validation.constraints.NotBlank;
import jakarta.validation.constraints.Positive;

public record ConnectRequest(
        @NotBlank String portName,
        @Positive Integer baudRate
) {
}
