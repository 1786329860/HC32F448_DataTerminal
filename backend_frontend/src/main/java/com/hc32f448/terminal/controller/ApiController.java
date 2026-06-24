package com.hc32f448.terminal.controller;

import com.hc32f448.terminal.dto.CommandRequest;
import com.hc32f448.terminal.dto.ConnectRequest;
import com.hc32f448.terminal.dto.ThresholdRequest;
import com.hc32f448.terminal.model.DeviceStatus;
import com.hc32f448.terminal.model.SensorData;
import com.hc32f448.terminal.service.ExcelExportService;
import com.hc32f448.terminal.service.SensorDataStore;
import com.hc32f448.terminal.service.SerialService;
import jakarta.validation.Valid;
import org.springframework.http.HttpHeaders;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.*;

import java.io.IOException;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.List;
import java.util.Map;

@RestController
@RequestMapping("/api")
@CrossOrigin
public class ApiController {
    private final SensorDataStore store;
    private final SerialService serialService;
    private final ExcelExportService excelExport;

    public ApiController(SensorDataStore store, SerialService serialService,
                         ExcelExportService excelExport) {
        this.store = store;
        this.serialService = serialService;
        this.excelExport = excelExport;
    }

    @GetMapping("/ports")
    public List<Map<String, String>> ports() {
        return serialService.listPorts();
    }

    @PostMapping("/serial/connect")
    public DeviceStatus connect(@Valid @RequestBody ConnectRequest request) {
        return serialService.connect(request.portName(), request.baudRate());
    }

    @PostMapping("/serial/disconnect")
    public DeviceStatus disconnect() {
        return serialService.disconnect();
    }

    @GetMapping("/status")
    public DeviceStatus status() {
        return serialService.status();
    }

    @GetMapping("/latest")
    public ResponseEntity<SensorData> latest() {
        return store.latest().map(ResponseEntity::ok).orElseGet(() -> ResponseEntity.noContent().build());
    }

    @GetMapping("/history")
    public List<SensorData> history() {
        return store.history();
    }

    @PostMapping("/history/clear")
    public Map<String, Object> clearHistory() {
        store.clear();
        return Map.of("ok", true);
    }

    @GetMapping("/history/export")
    public ResponseEntity<?> exportHistory() {
        List<SensorData> data = store.history();
        if (data.isEmpty()) {
            return ResponseEntity.status(404)
                    .body(Map.of("error", "暂无可导出的历史数据"));
        }
        try {
            byte[] bytes = excelExport.generate(data);
            String filename = "HC32F448_" +
                    LocalDateTime.now().format(DateTimeFormatter.ofPattern("yyyyMMdd_HHmmss")) +
                    ".xlsx";
            return ResponseEntity.ok()
                    .header(HttpHeaders.CONTENT_DISPOSITION,
                            "attachment; filename=\"" + filename + "\"")
                    .header(HttpHeaders.CONTENT_TYPE,
                            "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet")
                    .body(bytes);
        } catch (IOException ex) {
            return ResponseEntity.internalServerError()
                    .body(Map.of("error", "生成 Excel 失败: " + ex.getMessage()));
        }
    }

    @PostMapping("/command")
    public ResponseEntity<Map<String, Object>> command(@Valid @RequestBody CommandRequest request) {
        try {
            serialService.sendCommand(request.command());
            return ResponseEntity.ok(Map.of("ok", true, "command", request.command().trim()));
        } catch (IOException ex) {
            return ResponseEntity.badRequest().body(Map.of("ok", false, "error", ex.getMessage()));
        }
    }

    @PostMapping("/threshold")
    public ResponseEntity<Map<String, Object>> threshold(@Valid @RequestBody ThresholdRequest request) {
        if (request.warn() >= request.alarm()) {
            return ResponseEntity.badRequest().body(Map.of("ok", false, "error", "warn must be lower than alarm"));
        }
        try {
            serialService.sendCommand("THR " + request.warn() + " " + request.alarm());
            return ResponseEntity.ok(Map.of("ok", true, "warn", request.warn(), "alarm", request.alarm()));
        } catch (IOException ex) {
            return ResponseEntity.badRequest().body(Map.of("ok", false, "error", ex.getMessage()));
        }
    }

    @PostMapping("/control/start")
    public ResponseEntity<Map<String, Object>> start() {
        return command(new CommandRequest("START"));
    }

    @PostMapping("/control/stop")
    public ResponseEntity<Map<String, Object>> stop() {
        return command(new CommandRequest("STOP"));
    }
}
