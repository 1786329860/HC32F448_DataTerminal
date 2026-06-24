package com.hc32f448.terminal.service;

import com.hc32f448.terminal.model.AlarmLevel;
import com.hc32f448.terminal.model.SensorData;
import org.apache.poi.ss.usermodel.*;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;
import org.springframework.stereotype.Service;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.time.format.DateTimeFormatter;
import java.util.List;

@Service
public class ExcelExportService {

    private static final DateTimeFormatter TIME_FMT =
            DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");

    private static final String[] HEADERS = {
            "序号", "时间", "ADC Raw", "电压 (mV)", "告警等级", "预警阈值 (mV)", "报警阈值 (mV)"
    };

    public byte[] generate(List<SensorData> records) throws IOException {
        try (XSSFWorkbook wb = new XSSFWorkbook()) {
            Sheet sheet = wb.createSheet("采集数据");
            sheet.setAutobreaks(true);

            /* ---- Cell styles ---- */
            CellStyle headerStyle = createHeaderStyle(wb);
            CellStyle normalStyle = createNormalStyle(wb);
            CellStyle warnStyle   = createColoredStyle(wb, (short) 13);  /* light yellow */
            CellStyle alarmStyle  = createColoredStyle(wb, (short) 45);  /* light red   */

            /* ---- Header row ---- */
            Row header = sheet.createRow(0);
            for (int i = 0; i < HEADERS.length; i++) {
                Cell cell = header.createCell(i);
                cell.setCellValue(HEADERS[i]);
                cell.setCellStyle(headerStyle);
            }
            sheet.createFreezePane(0, 1);

            /* ---- Data rows ---- */
            int rowIdx = 1;
            for (SensorData d : records) {
                Row row = sheet.createRow(rowIdx);
                CellStyle style = (d.level() == AlarmLevel.ALARM) ? alarmStyle
                                : (d.level() == AlarmLevel.WARN)  ? warnStyle
                                : normalStyle;

                int col = 0;
                setCell(row, col++, rowIdx,       style);
                setCell(row, col++, d.time() != null ? d.time().format(TIME_FMT) : "", style);
                setCell(row, col++, d.raw(),       style);
                setCell(row, col++, d.mv(),        style);
                setCell(row, col++, d.level() != null ? d.level().name() : "", style);
                setCell(row, col++, d.warn(),       style);
                setCell(row, col++, d.alarm(),      style);
                rowIdx++;
            }

            /* ---- Auto-size columns ---- */
            for (int i = 0; i < HEADERS.length; i++) {
                sheet.autoSizeColumn(i);
                /* Add a bit of extra padding so columns don't look cramped */
                sheet.setColumnWidth(i, Math.min(sheet.getColumnWidth(i) + 600, 15000));
            }

            /* ---- Write to bytes ---- */
            ByteArrayOutputStream out = new ByteArrayOutputStream(64 * 1024);
            wb.write(out);
            return out.toByteArray();
        }
    }

    /* ---- Helper methods ---- */

    private static void setCell(Row row, int col, Object value, CellStyle style) {
        Cell cell = row.createCell(col);
        cell.setCellStyle(style);
        if (value instanceof Number num) {
            cell.setCellValue(num.doubleValue());
        } else {
            cell.setCellValue(String.valueOf(value));
        }
    }

    private static CellStyle createHeaderStyle(Workbook wb) {
        CellStyle s = wb.createCellStyle();
        Font font = wb.createFont();
        font.setBold(true);
        font.setFontHeightInPoints((short) 11);
        s.setFont(font);
        s.setFillForegroundColor(IndexedColors.PALE_BLUE.getIndex());
        s.setFillPattern(FillPatternType.SOLID_FOREGROUND);
        s.setBorderBottom(BorderStyle.THIN);
        s.setBorderTop(BorderStyle.THIN);
        s.setBorderLeft(BorderStyle.THIN);
        s.setBorderRight(BorderStyle.THIN);
        s.setAlignment(HorizontalAlignment.CENTER);
        return s;
    }

    private static CellStyle createNormalStyle(Workbook wb) {
        CellStyle s = wb.createCellStyle();
        s.setBorderBottom(BorderStyle.THIN);
        s.setBorderTop(BorderStyle.THIN);
        s.setBorderLeft(BorderStyle.THIN);
        s.setBorderRight(BorderStyle.THIN);
        s.setAlignment(HorizontalAlignment.CENTER);
        return s;
    }

    private static CellStyle createColoredStyle(Workbook wb, short colorIndex) {
        CellStyle s = createNormalStyle(wb);
        s.setFillForegroundColor(colorIndex);
        s.setFillPattern(FillPatternType.SOLID_FOREGROUND);
        return s;
    }
}
