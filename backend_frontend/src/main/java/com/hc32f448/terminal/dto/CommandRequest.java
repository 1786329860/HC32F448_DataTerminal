package com.hc32f448.terminal.dto;

import jakarta.validation.constraints.NotBlank;

public record CommandRequest(@NotBlank String command) {
}
