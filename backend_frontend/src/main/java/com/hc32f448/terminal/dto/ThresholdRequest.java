package com.hc32f448.terminal.dto;

import jakarta.validation.constraints.Max;
import jakarta.validation.constraints.Min;

public record ThresholdRequest(
        @Min(0) @Max(3300) int warn,
        @Min(1) @Max(3300) int alarm
) {
}
