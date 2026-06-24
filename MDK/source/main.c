/**
 *******************************************************************************
 * @file  main.c
 * @brief HC32F448 Data Acquisition & Alarm Terminal - Standalone
 *
 *  Pin assignment (LQFP80, datasheet 3.1.1):
 *  -------------------------------------------------------
 *  PC0   (Pin11)  ADC12_IN10     Analog input (potentiometer)
 *  PC10  (Pin63)  USART2_TX      Func36, FG1
 *  PC11  (Pin64)  USART2_RX      Func37, FG1
 *  PA8   (Pin53)  External RED LED    GPIO output, active HIGH
 *  PC6   (Pin49)  External GREEN LED  GPIO output, active HIGH
 *  PA12  (Pin57)  External BLUE LED   GPIO output, active HIGH
 *  -------------------------------------------------------
 *
 *  External LEDs:
 *    PA8  = Red
 *    PC6  = Green
 *    PA12 = Blue
 *
 *  Serial: 115200 8N1, type HELP for commands
 *******************************************************************************
 */
#include "main.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>


/* ====================================================================
 *  Constants
 * ==================================================================== */

/* --- USART2 --- */
#define USART_UNIT              CM_USART2
#define USART_CLK_PERIPH        (FCG3_PERIPH_USART2)
#define USART_TX_PORT           (GPIO_PORT_C)
#define USART_TX_PIN            (GPIO_PIN_10)
#define USART_TX_FUNC           (GPIO_FUNC_36)
#define USART_RX_PORT           (GPIO_PORT_C)
#define USART_RX_PIN            (GPIO_PIN_11)
#define USART_RX_FUNC           (GPIO_FUNC_37)
#define USART_BAUDRATE          (115200UL)
#define USART_RX_ERR_IRQn       (INT000_IRQn)
#define USART_RX_ERR_INT_SRC    (INT_SRC_USART2_EI)
#define USART_RX_FULL_IRQn      (INT001_IRQn)
#define USART_RX_FULL_INT_SRC   (INT_SRC_USART2_RI)
#define UART_RX_RING_SIZE       (128U)

/* --- ADC1 --- */
#define ADC_UNIT                CM_ADC1
#define ADC_CLK_PERIPH          (FCG3_PERIPH_ADC1)
#define ADC_CH_SENSOR           (ADC_CH10)
#define ADC_CH_PORT             (GPIO_PORT_C)
#define ADC_CH_PIN              (GPIO_PIN_00)
#define ADC_SEQ                 (ADC_SEQ_A)
#define ADC_EOC_FLAG            (ADC_FLAG_EOCA)
#define ADC_TIMEOUT             (1000U)
#define ADC_VREF_MV             (3300UL)
#define ADC_MAX_VALUE           (4095UL)

/* --- I2C pins for TCA9539 --- */
#define I2C_SDA_PORT            (GPIO_PORT_E)
#define I2C_SDA_PIN             (GPIO_PIN_00)
#define I2C_SCL_PORT            (GPIO_PORT_E)
#define I2C_SCL_PIN             (GPIO_PIN_01)
#define TCA9539_RST_PORT        (GPIO_PORT_B)
#define TCA9539_RST_PIN         (GPIO_PIN_14)

/* --- TCA9539 I2C address --- */
/* Official EV_HC32F448_LQFP80 BSP uses 7-bit address 0x74. */
/* Bit-bang transfers send the 8-bit write byte, so 0x74 << 1 = 0xE8. */
#define TCA9539_I2C_7BIT_ADDR   (0x74U)
#define TCA9539_I2C_WRITE_ADDR  ((uint8_t)(TCA9539_I2C_7BIT_ADDR << 1U))

/* --- TCA9539 registers --- */
#define TCA9539_REG_IN0         (0x00U)
#define TCA9539_REG_IN1         (0x01U)
#define TCA9539_REG_OUT0        (0x02U)
#define TCA9539_REG_OUT1        (0x03U)
#define TCA9539_REG_POL0        (0x04U)
#define TCA9539_REG_POL1        (0x05U)
#define TCA9539_REG_CFG0        (0x06U)
#define TCA9539_REG_CFG1        (0x07U)

/* --- External LED GPIOs, active HIGH --- */
#define EXT_LED_RED_PORT        (GPIO_PORT_A)
#define EXT_LED_RED_PIN         (GPIO_PIN_08)
#define EXT_LED_GREEN_PORT      (GPIO_PORT_C)
#define EXT_LED_GREEN_PIN       (GPIO_PIN_06)
#define EXT_LED_BLUE_PORT       (GPIO_PORT_A)
#define EXT_LED_BLUE_PIN        (GPIO_PIN_12)

/* --- LED bitmask used by application logic --- */
#define LED_RED                 (0x01U)
#define LED_GREEN               (0x02U)
#define LED_BLUE                (0x04U)
#define LED_YELLOW              (LED_GREEN)     /* Keep Y as an old command alias. */
#define LED_ALL                 (LED_RED | LED_GREEN | LED_BLUE)

/* --- UART command --- */
#define UART_CMD_BUF_SIZE       (64U)

/* --- Period range --- */
#define PERIOD_MIN_MS           (100UL)
#define PERIOD_MAX_MS           (5000UL)

/* --- Local sampling and alarm behavior --- */
#define CONTROL_PERIOD_MS       (100UL)
#define ALERT_HOLD_MS           (5000UL)
#define BLINK_PERIOD_MS         (250UL)


typedef enum {
    APP_LEVEL_NORMAL = 0,
    APP_LEVEL_WARN,
    APP_LEVEL_ALARM
} en_app_level_t;


/* ====================================================================
 *  Global variables
 * ==================================================================== */
static uint16_t g_warn_mv       = 1800U;
static uint16_t g_alarm_mv      = 2600U;
static uint32_t g_period_ms     = 100UL;
static uint8_t  g_report_enable = 0U;

static char     g_cmd_buf[UART_CMD_BUF_SIZE];
static uint8_t  g_cmd_len = 0U;
static uint32_t g_cmd_last_rx_tick = 0UL;
static uint8_t  g_led_state = 0x00U;
static uint16_t g_latest_raw = 0U;
static uint16_t g_latest_mv = 0U;
static en_app_level_t g_latest_level = APP_LEVEL_NORMAL;
static en_app_level_t g_led_level = APP_LEVEL_NORMAL;
static uint32_t g_level_hold_ms = 0UL;
static uint32_t g_blink_ms = 0UL;
static uint8_t g_blink_on = 1U;
static volatile uint8_t g_uart_rx_ring[UART_RX_RING_SIZE];
static volatile uint16_t g_uart_rx_head = 0U;
static volatile uint16_t g_uart_rx_tail = 0U;
static volatile uint16_t g_uart_rx_overflow = 0U;

/* SysTick millisecond counter - accurate timebase from hardware timer */
static volatile uint32_t g_sys_tick_ms = 0U;


/* ====================================================================
 *  Function declarations
 * ==================================================================== */
static void App_ClkCfg(void);
static void Sys_DelayMs(uint32_t ms);

static void App_UART_Init(void);
static void USART_RxFull_IrqCallback(void);
static void USART_RxError_IrqCallback(void);
static uint8_t UART_RingPop(uint8_t *data);
static void UART_PutChar(char ch);
static void UART_PutString(const char *str);
static void UART_Printf(const char *fmt, ...);

static void App_ADC_Init(void);
static uint16_t App_ADC_ReadRaw(void);
static uint16_t App_ADC_RawToMv(uint16_t raw);

static void App_LED_Init(void);
static void I2C_BB_Init(void);
static void I2C_Delay(void);
static void I2C_Start(void);
static void I2C_Stop(void);
static uint8_t I2C_WriteByte(uint8_t byte);
static uint8_t I2C_ReadByte(uint8_t ack);
static uint8_t TCA9539_WriteReg(uint8_t reg, uint8_t val);
static uint8_t TCA9539_ReadReg(uint8_t reg);
static void LED_SetOutput(uint8_t mask);
static void LED_AllOff(void);
static void LED_On(uint8_t led);
static void LED_TurnOn(uint8_t led);
static void LED_TurnOff(uint8_t led);
static void LED_Debug(void);
static void LED_TestAllPins(void);
static en_app_level_t GetLevel(uint16_t mv);
static const char *LevelToString(en_app_level_t level);
static void ResetAlertState(void);
static void UpdateLed(en_app_level_t level, uint32_t delta_ms);
static void ControlTask100ms(void);

static void PrintHelp(void);
static void PrintData(void);
static void ProcessUart(void);
static uint8_t IsCompleteCommandWithoutEnter(void);
static void ProcessCommandBuffer(void);
static void ParseCommand(char *cmd);
static void ManualLed(const char *led, const char *state);


/* ====================================================================
 *  Clock config - use internal HRC (no external crystal needed)
 * ==================================================================== */
static void App_ClkCfg(void)
{
    /* Use internal HRC as system clock (no PLL, actual freq ~16/20MHz) */
    CLK_SetSysClockSrc(CLK_SYSCLK_SRC_HRC);
    /* All bus clocks = system clock (no division) */
    CLK_SetClockDiv(CLK_BUS_CLK_ALL, (CLK_HCLK_DIV1 | CLK_EXCLK_DIV1 |
                    CLK_PCLK0_DIV1 | CLK_PCLK1_DIV1 |
                    CLK_PCLK2_DIV1 | CLK_PCLK3_DIV1 |
                    CLK_PCLK4_DIV1));
    /* Refresh SystemCoreClock to match actual HRC frequency */
    SystemCoreClockUpdate();
}


/* ====================================================================
 *  SysTick timer - accurate 1ms timebase (replaces busy-wait delay)
 * ==================================================================== */

/*
 * SysTick ISR - fires every 1ms, increments global tick counter.
 * Overrides the weak default handler in startup_hc32f448.s.
 */
void SysTick_Handler(void)
{
    g_sys_tick_ms++;
}

/*
 * Blocking delay based on SysTick (accurate regardless of CPU clock).
 */
static void Sys_DelayMs(uint32_t ms)
{
    uint32_t start = g_sys_tick_ms;
    while ((g_sys_tick_ms - start) < ms) {
        /* spin */
    }
}


/* ====================================================================
 *  USART2 init and output
 * ==================================================================== */
static void App_UART_Init(void)
{
    stc_usart_uart_init_t stcUartInit;

    FCG_Fcg3PeriphClockCmd(USART_CLK_PERIPH, ENABLE);

    /* PC10 = USART2_TX (Func36) */
    GPIO_SetFunc(USART_TX_PORT, USART_TX_PIN, USART_TX_FUNC);
    /* PC11 = USART2_RX (Func37) */
    GPIO_SetFunc(USART_RX_PORT, USART_RX_PIN, USART_RX_FUNC);

    (void)USART_UART_StructInit(&stcUartInit);
    stcUartInit.u32Baudrate = USART_BAUDRATE;
    (void)USART_UART_Init(USART_UNIT, &stcUartInit, NULL);

    (void)INTC_IrqInstallHandle(USART_RX_ERR_IRQn, USART_RX_ERR_INT_SRC,
                                DDL_IRQ_PRIO_DEFAULT, USART_RxError_IrqCallback);
    (void)INTC_IrqInstallHandle(USART_RX_FULL_IRQn, USART_RX_FULL_INT_SRC,
                                DDL_IRQ_PRIO_DEFAULT, USART_RxFull_IrqCallback);

    USART_FuncCmd(USART_UNIT, USART_TX | USART_RX | USART_INT_RX, ENABLE);
}

static void USART_RxFull_IrqCallback(void)
{
    uint16_t next;
    uint8_t data = (uint8_t)USART_ReadData(USART_UNIT);

    next = (uint16_t)((g_uart_rx_head + 1U) % UART_RX_RING_SIZE);
    if (next != g_uart_rx_tail) {
        g_uart_rx_ring[g_uart_rx_head] = data;
        g_uart_rx_head = next;
    } else {
        g_uart_rx_overflow++;
    }
}

static void USART_RxError_IrqCallback(void)
{
    (void)USART_ReadData(USART_UNIT);
    USART_ClearStatus(USART_UNIT, USART_FLAG_PARITY_ERR | USART_FLAG_FRAME_ERR | USART_FLAG_OVERRUN);
}

static uint8_t UART_RingPop(uint8_t *data)
{
    if (g_uart_rx_head == g_uart_rx_tail) {
        return 0U;
    }

    *data = g_uart_rx_ring[g_uart_rx_tail];
    g_uart_rx_tail = (uint16_t)((g_uart_rx_tail + 1U) % UART_RX_RING_SIZE);
    return 1U;
}

static void UART_PutChar(char ch)
{
    USART_WriteData(USART_UNIT, (uint16_t)ch);
    while (USART_GetStatus(USART_UNIT, USART_FLAG_TX_EMPTY) == RESET) {
    }
}

static void UART_PutString(const char *str)
{
    while (*str != '\0') {
        if (*str == '\n') {
            UART_PutChar('\r');
        }
        UART_PutChar(*str);
        str++;
    }
}

static void UART_Printf(const char *fmt, ...)
{
    char buf[128];
    va_list args;
    va_start(args, fmt);
    (void)vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    UART_PutString(buf);
}

int fputc(int ch, FILE *f)
{
    (void)f;
    UART_PutChar((char)ch);
    return ch;
}


/* ====================================================================
 *  ADC1 init and read
 * ==================================================================== */
static void App_ADC_Init(void)
{
    stc_adc_init_t stcAdcInit;
    stc_gpio_init_t stcGpioInit;

    FCG_Fcg3PeriphClockCmd(ADC_CLK_PERIPH, ENABLE);

    (void)ADC_StructInit(&stcAdcInit);
    (void)ADC_Init(ADC_UNIT, &stcAdcInit);

    /* PC0 = analog input */
    (void)GPIO_StructInit(&stcGpioInit);
    stcGpioInit.u16PinAttr = PIN_ATTR_ANALOG;
    (void)GPIO_Init(ADC_CH_PORT, ADC_CH_PIN, &stcGpioInit);

    ADC_ChCmd(ADC_UNIT, ADC_SEQ, ADC_CH_SENSOR, ENABLE);
    ADC_SetSampleTime(ADC_UNIT, ADC_CH_SENSOR, 0x40U);
    ADC_ConvDataAverageConfig(ADC_UNIT, ADC_AVG_CNT8);
    ADC_ConvDataAverageChCmd(ADC_UNIT, ADC_CH_SENSOR, ENABLE);
}

static uint16_t App_ADC_ReadRaw(void)
{
    uint32_t timeout = 0UL;
    ADC_Start(ADC_UNIT);
    while (ADC_GetStatus(ADC_UNIT, ADC_EOC_FLAG) == RESET) {
        if (timeout++ > ADC_TIMEOUT) {
            ADC_Stop(ADC_UNIT);
            return 0U;
        }
    }
    ADC_ClearStatus(ADC_UNIT, ADC_EOC_FLAG);
    return (uint16_t)ADC_GetValue(ADC_UNIT, ADC_CH_SENSOR);
}

static uint16_t App_ADC_RawToMv(uint16_t raw)
{
    return (uint16_t)(((uint32_t)raw * ADC_VREF_MV) / ADC_MAX_VALUE);
}


/* ====================================================================
 *  I2C bit-bang driver for TCA9539
 * ==================================================================== */

static void SDA_SetOutput(void)
{
    stc_gpio_init_t stcGpio;
    (void)GPIO_StructInit(&stcGpio);
    stcGpio.u16PinDir = PIN_DIR_OUT;
    stcGpio.u16PinOutputType = PIN_OUT_TYPE_NMOS;
    stcGpio.u16Latch = PIN_LATCH_ON;
    (void)GPIO_Init(I2C_SDA_PORT, I2C_SDA_PIN, &stcGpio);
}

static void SDA_SetInput(void)
{
    stc_gpio_init_t stcGpio;
    (void)GPIO_StructInit(&stcGpio);
    stcGpio.u16PinDir = PIN_DIR_IN;
    stcGpio.u16Latch = PIN_LATCH_ON;
    (void)GPIO_Init(I2C_SDA_PORT, I2C_SDA_PIN, &stcGpio);
}

static void SDA_Low(void)
{
    SDA_SetOutput();
    GPIO_ResetPins(I2C_SDA_PORT, I2C_SDA_PIN);
}

static void SDA_High(void)
{
    SDA_SetInput();
}

static uint8_t SDA_Read(void)
{
    return (GPIO_ReadInputPins(I2C_SDA_PORT, I2C_SDA_PIN) != 0U) ? 1U : 0U;
}

static void SCL_High(void)
{
    GPIO_SetPins(I2C_SCL_PORT, I2C_SCL_PIN);
}

static void SCL_Low(void)
{
    GPIO_ResetPins(I2C_SCL_PORT, I2C_SCL_PIN);
}

static void I2C_Delay(void)
{
    volatile uint32_t i = 30U;
    while (i > 0U) {
        i--;
    }
}

static void I2C_BB_Init(void)
{
    stc_gpio_init_t stcGpio;

    /* SDA: PE0 open-drain */
    (void)GPIO_StructInit(&stcGpio);
    stcGpio.u16PinDir = PIN_DIR_OUT;
    stcGpio.u16PinOutputType = PIN_OUT_TYPE_NMOS;
    stcGpio.u16Latch = PIN_LATCH_ON;
    (void)GPIO_Init(I2C_SDA_PORT, I2C_SDA_PIN, &stcGpio);

    /* SCL: PE1 open-drain */
    (void)GPIO_StructInit(&stcGpio);
    stcGpio.u16PinDir = PIN_DIR_OUT;
    stcGpio.u16PinOutputType = PIN_OUT_TYPE_NMOS;
    stcGpio.u16Latch = PIN_LATCH_ON;
    (void)GPIO_Init(I2C_SCL_PORT, I2C_SCL_PIN, &stcGpio);

    /* PB14/IOEXP_RST: TCA9539 RESET push-pull, active LOW */
    (void)GPIO_StructInit(&stcGpio);
    stcGpio.u16PinDir = PIN_DIR_OUT;
    stcGpio.u16PinOutputType = PIN_OUT_TYPE_CMOS;
    stcGpio.u16Latch = PIN_LATCH_ON;
    (void)GPIO_Init(TCA9539_RST_PORT, TCA9539_RST_PIN, &stcGpio);

    /* Release I2C bus */
    SDA_High();
    SCL_High();
    I2C_Delay();

    /* Hardware reset TCA9539: active LOW */
    GPIO_ResetPins(TCA9539_RST_PORT, TCA9539_RST_PIN);
    Sys_DelayMs(10U);
    GPIO_SetPins(TCA9539_RST_PORT, TCA9539_RST_PIN);
    Sys_DelayMs(100U);
}

static void I2C_Start(void)
{
    SDA_High();
    SCL_High();
    I2C_Delay();
    SDA_Low();
    I2C_Delay();
    SCL_Low();
    I2C_Delay();
}

static void I2C_Stop(void)
{
    SDA_Low();
    I2C_Delay();
    SCL_High();
    I2C_Delay();
    SDA_High();
    I2C_Delay();
}

static uint8_t I2C_WriteByte(uint8_t byte)
{
    uint8_t i;
    uint8_t ack;

    for (i = 0U; i < 8U; i++) {
        if (byte & 0x80U) {
            SDA_High();
        } else {
            SDA_Low();
        }
        byte <<= 1;
        I2C_Delay();
        SCL_High();
        I2C_Delay();
        SCL_Low();
        I2C_Delay();
    }

    /* ACK bit */
    SDA_High();
    I2C_Delay();
    SCL_High();
    I2C_Delay();
    ack = SDA_Read();
    SCL_Low();
    I2C_Delay();

    return ack;
}

static uint8_t I2C_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t byte = 0U;

    SDA_High();

    for (i = 0U; i < 8U; i++) {
        byte <<= 1;
        SCL_High();
        I2C_Delay();
        if (SDA_Read()) {
            byte |= 0x01U;
        }
        SCL_Low();
        I2C_Delay();
    }

    if (ack != 0U) {
        SDA_Low();
    } else {
        SDA_High();
    }
    I2C_Delay();
    SCL_High();
    I2C_Delay();
    SCL_Low();
    I2C_Delay();
    SDA_High();

    return byte;
}


/* ====================================================================
 *  TCA9539 operations
 * ==================================================================== */
static uint8_t TCA9539_WriteReg(uint8_t reg, uint8_t val)
{
    uint8_t ack;
    I2C_Start();
    ack = I2C_WriteByte(TCA9539_I2C_WRITE_ADDR);
    if (ack != 0U) { I2C_Stop(); return 1U; }
    ack = I2C_WriteByte(reg);
    if (ack != 0U) { I2C_Stop(); return 2U; }
    ack = I2C_WriteByte(val);
    if (ack != 0U) { I2C_Stop(); return 3U; }
    I2C_Stop();
    return 0U;
}

static uint8_t TCA9539_ReadReg(uint8_t reg)
{
    uint8_t val;
    I2C_Start();
    I2C_WriteByte(TCA9539_I2C_WRITE_ADDR);
    I2C_WriteByte(reg);
    I2C_Start();  /* repeated start */
    I2C_WriteByte((uint8_t)(TCA9539_I2C_WRITE_ADDR | 0x01U));  /* read bit */
    val = I2C_ReadByte(0U);  /* NACK after last byte */
    I2C_Stop();
    return val;
}

/* Scan a single I2C address: returns 1 if ACK, 0 if NACK */
static uint8_t I2C_ScanAddr(uint8_t addr)
{
    uint8_t ack;
    I2C_Start();
    ack = I2C_WriteByte(addr);
    I2C_Stop();
    return (ack == 0U) ? 1U : 0U;  /* ack==0 means device responded */
}

/* Scan a range of I2C addresses and report which respond */
static void I2C_ScanAll(void)
{
    uint8_t addr;
    uint8_t found = 0U;

    UART_PutString("I2C bus scan: 8-bit write addr / 7-bit addr\r\n");
    for (addr = 0x02U; addr < 0xFEU; addr += 2U) {  /* only even (write) addrs */
        if (I2C_ScanAddr(addr)) {
            UART_Printf("  Found 0x%02X / 0x%02X\r\n", addr, (uint8_t)(addr >> 1U));
            found++;
        }
    }
    if (found == 0U) {
        UART_PutString("  No devices found! Check PE0/PE1 wiring\r\n");
    } else {
        UART_Printf("  Total: %u device(s)\r\n", found);
    }
}

static void LED_SetOutput(uint8_t mask)
{
    g_led_state = (uint8_t)(mask & LED_ALL);

    if ((g_led_state & LED_RED) != 0U) {
        GPIO_SetPins(EXT_LED_RED_PORT, EXT_LED_RED_PIN);
    } else {
        GPIO_ResetPins(EXT_LED_RED_PORT, EXT_LED_RED_PIN);
    }

    if ((g_led_state & LED_GREEN) != 0U) {
        GPIO_SetPins(EXT_LED_GREEN_PORT, EXT_LED_GREEN_PIN);
    } else {
        GPIO_ResetPins(EXT_LED_GREEN_PORT, EXT_LED_GREEN_PIN);
    }

    if ((g_led_state & LED_BLUE) != 0U) {
        GPIO_SetPins(EXT_LED_BLUE_PORT, EXT_LED_BLUE_PIN);
    } else {
        GPIO_ResetPins(EXT_LED_BLUE_PORT, EXT_LED_BLUE_PIN);
    }
}

static void LED_AllOff(void)
{
    LED_SetOutput(0x00U);
}

static void LED_On(uint8_t led)
{
    LED_SetOutput(led);
}

static void LED_TurnOn(uint8_t led)
{
    LED_SetOutput(g_led_state | led);
}

static void LED_TurnOff(uint8_t led)
{
    LED_SetOutput(g_led_state & ~led);
}

static void App_LED_Init(void)
{
    stc_gpio_init_t stcGpio;

    (void)GPIO_StructInit(&stcGpio);
    stcGpio.u16PinDir = PIN_DIR_OUT;
    stcGpio.u16PinOutputType = PIN_OUT_TYPE_CMOS;
    stcGpio.u16Latch = PIN_LATCH_OFF;

    (void)GPIO_Init(EXT_LED_RED_PORT, EXT_LED_RED_PIN, &stcGpio);
    (void)GPIO_Init(EXT_LED_GREEN_PORT, EXT_LED_GREEN_PIN, &stcGpio);
    (void)GPIO_Init(EXT_LED_BLUE_PORT, EXT_LED_BLUE_PIN, &stcGpio);

    LED_AllOff();
}

static void LED_Debug(void)
{
    uint8_t old_state = g_led_state;

    UART_PutString("\r\nLEDDBG external GPIO test start.\r\n");
    UART_PutString("PA8=RED, PC6=GREEN, PA12=BLUE, active HIGH.\r\n");

    UART_PutString("RED ON 1s\r\n");
    LED_On(LED_RED);
    Sys_DelayMs(1000U);

    UART_PutString("GREEN ON 1s\r\n");
    LED_On(LED_GREEN);
    Sys_DelayMs(1000U);

    UART_PutString("BLUE ON 1s\r\n");
    LED_On(LED_BLUE);
    Sys_DelayMs(1000U);

    UART_PutString("ALL ON 1s\r\n");
    LED_On(LED_ALL);
    Sys_DelayMs(1000U);

    LED_SetOutput(old_state);
    UART_PutString("LEDDBG done.\r\n\r\n");
}

static void LED_TestAllPins(void)
{
    LED_Debug();
}

static en_app_level_t GetLevel(uint16_t mv)
{
    if (mv >= g_alarm_mv) {
        return APP_LEVEL_ALARM;
    }
    if (mv >= g_warn_mv) {
        return APP_LEVEL_WARN;
    }
    return APP_LEVEL_NORMAL;
}

static const char *LevelToString(en_app_level_t level)
{
    if (level == APP_LEVEL_ALARM) {
        return "ALARM";
    }
    if (level == APP_LEVEL_WARN) {
        return "WARN";
    }
    return "NORMAL";
}

static void ResetAlertState(void)
{
    g_led_level = APP_LEVEL_NORMAL;
    g_level_hold_ms = 0UL;
    g_blink_ms = 0UL;
    g_blink_on = 1U;
}

static void UpdateLed(en_app_level_t level, uint32_t delta_ms)
{
    uint8_t target_led = LED_BLUE;

    if (level != g_led_level) {
        g_led_level = level;
        g_level_hold_ms = (level == APP_LEVEL_NORMAL) ? 0UL : delta_ms;
        g_blink_ms = 0UL;
        g_blink_on = 1U;
    } else if (g_level_hold_ms < ALERT_HOLD_MS) {
        g_level_hold_ms += delta_ms;
        if (g_level_hold_ms > ALERT_HOLD_MS) {
            g_level_hold_ms = ALERT_HOLD_MS;
        }
    }

    if (level == APP_LEVEL_NORMAL) {
        g_level_hold_ms = 0UL;
        g_blink_ms = 0UL;
        g_blink_on = 1U;
        LED_On(LED_BLUE);
        return;
    }

    target_led = (level == APP_LEVEL_ALARM) ? LED_RED : LED_GREEN;
    if (g_level_hold_ms >= ALERT_HOLD_MS) {
        g_blink_ms += delta_ms;
        if (g_blink_ms >= BLINK_PERIOD_MS) {
            g_blink_ms = 0UL;
            g_blink_on = (g_blink_on == 0U) ? 1U : 0U;
        }

        if (g_blink_on != 0U) {
            LED_On(target_led);
        } else {
            LED_AllOff();
        }
    } else {
        LED_On(target_led);
    }
}

static void ControlTask100ms(void)
{
    g_latest_raw = App_ADC_ReadRaw();
    g_latest_mv = App_ADC_RawToMv(g_latest_raw);
    g_latest_level = GetLevel(g_latest_mv);
    UpdateLed(g_latest_level, CONTROL_PERIOD_MS);
}


/* ====================================================================
 *  UART command processing
 * ==================================================================== */
static void PrintHelp(void)
{
    UART_Printf("\r\n==== HC32F448 Data Terminal ====\r\n");
    UART_Printf("HELP                 show commands\r\n");
    UART_Printf("GET                  read once\r\n");
    UART_Printf("START                enable periodic report\r\n");
    UART_Printf("STOP                 disable periodic report\r\n");
    UART_Printf("PERIOD 100           set report period, 100~5000 ms\r\n");
    UART_Printf("THR 1800 2600        set warn/alarm threshold in mV\r\n");
    UART_Printf("LED R ON             LED R/G/B/ALL ON/OFF (Y also means G)\r\n");
    UART_Printf("LEDDBG               test external LEDs: PA8/PC6/PA12\r\n");
    UART_Printf("LEDTEST              same as LEDDBG\r\n");
    UART_Printf("RX overflow          %u\r\n", g_uart_rx_overflow);
    UART_Printf("Current: period=%lu ms, warn=%u mV, alarm=%u mV\r\n\r\n",
                g_period_ms, g_warn_mv, g_alarm_mv);
}

static void PrintData(void)
{
    UART_Printf("DATA raw=%u mv=%u level=%s warn=%u alarm=%u hold=%lu blink=%u\r\n",
                g_latest_raw, g_latest_mv, LevelToString(g_latest_level),
                g_warn_mv, g_alarm_mv, g_level_hold_ms,
                (g_level_hold_ms >= ALERT_HOLD_MS) ? 1U : 0U);
}

static void ProcessUart(void)
{
    uint8_t rx;

    while (UART_RingPop(&rx) != 0U) {
        char ch = (char)rx;

        if ((ch == '\r') || (ch == '\n')) {
            if (g_cmd_len > 0U) {
                ProcessCommandBuffer();
            }
        } else if (g_cmd_len < (UART_CMD_BUF_SIZE - 1U)) {
            if ((ch >= 'a') && (ch <= 'z')) {
                ch = (char)(ch - 'a' + 'A');
            }
            UART_PutChar(ch);
            g_cmd_buf[g_cmd_len++] = ch;
            g_cmd_last_rx_tick = g_sys_tick_ms;
            if (IsCompleteCommandWithoutEnter() != 0U) {
                ProcessCommandBuffer();
            }
        } else {
            g_cmd_len = 0U;
            g_cmd_last_rx_tick = 0UL;
            UART_PutString("ERR command too long\r\n");
        }
    }
}

static uint8_t IsCompleteCommandWithoutEnter(void)
{
    if (g_cmd_len == 0U) {
        return 0U;
    }

    g_cmd_buf[g_cmd_len] = '\0';

    if ((strcmp(g_cmd_buf, "I2C") == 0) ||
        (strcmp(g_cmd_buf, "GET") == 0) ||
        (strcmp(g_cmd_buf, "HELP") == 0) ||
        (strcmp(g_cmd_buf, "LEDDBG") == 0) ||
        (strcmp(g_cmd_buf, "LEDTEST") == 0) ||
        (strcmp(g_cmd_buf, "START") == 0) ||
        (strcmp(g_cmd_buf, "STOP") == 0) ||
        (strcmp(g_cmd_buf, "LED R ON") == 0) ||
        (strcmp(g_cmd_buf, "LED R OFF") == 0) ||
        (strcmp(g_cmd_buf, "LED Y ON") == 0) ||
        (strcmp(g_cmd_buf, "LED Y OFF") == 0) ||
        (strcmp(g_cmd_buf, "LED G ON") == 0) ||
        (strcmp(g_cmd_buf, "LED G OFF") == 0) ||
        (strcmp(g_cmd_buf, "LED B ON") == 0) ||
        (strcmp(g_cmd_buf, "LED B OFF") == 0) ||
        (strcmp(g_cmd_buf, "LED ALL ON") == 0) ||
        (strcmp(g_cmd_buf, "LED ALL OFF") == 0)) {
        return 1U;
    }

    return 0U;
}

static void ProcessCommandBuffer(void)
{
    if (g_cmd_len == 0U) {
        return;
    }

    g_cmd_buf[g_cmd_len] = '\0';
    UART_PutString("\r\n> ");
    UART_PutString(g_cmd_buf);
    UART_PutString("\r\n");
    ParseCommand(g_cmd_buf);
    g_cmd_len = 0U;
    g_cmd_last_rx_tick = 0UL;
}

static void ParseCommand(char *cmd)
{
    char *arg1;
    char *arg2;
    char *arg3;

    arg1 = strtok(cmd, " ");
    arg2 = strtok(NULL, " ");
    arg3 = strtok(NULL, " ");

    if (arg1 == NULL) {
        return;
    }

    if (strcmp(arg1, "HELP") == 0) {
        PrintHelp();
    } else if (strcmp(arg1, "GET") == 0) {
        PrintData();
    } else if (strcmp(arg1, "LEDTEST") == 0) {
        LED_TestAllPins();
    } else if (strcmp(arg1, "LEDDBG") == 0) {
        LED_Debug();
    } else if (strcmp(arg1, "START") == 0) {
        g_report_enable = 1U;
        UART_PutString("OK report started\r\n");
    } else if (strcmp(arg1, "STOP") == 0) {
        g_report_enable = 0U;
        UART_PutString("OK report stopped\r\n");
    } else if ((strcmp(arg1, "PERIOD") == 0) && (arg2 != NULL)) {
        uint32_t val = (uint32_t)atoi(arg2);
        if ((val >= PERIOD_MIN_MS) && (val <= PERIOD_MAX_MS)) {
            g_period_ms = val;
            UART_Printf("OK period=%lu ms\r\n", g_period_ms);
        } else {
            UART_Printf("ERR period range: %lu~%lu ms\r\n",
                        PERIOD_MIN_MS, PERIOD_MAX_MS);
        }
    } else if ((strcmp(arg1, "THR") == 0) && (arg2 != NULL) && (arg3 != NULL)) {
        uint16_t warn  = (uint16_t)atoi(arg2);
        uint16_t alarm = (uint16_t)atoi(arg3);
        if ((warn < alarm) && (alarm <= ADC_VREF_MV)) {
            g_warn_mv  = warn;
            g_alarm_mv = alarm;
            ResetAlertState();
            ControlTask100ms();
            UART_Printf("OK warn=%u mV alarm=%u mV\r\n",
                        g_warn_mv, g_alarm_mv);
        } else {
            UART_Printf("ERR require: 0 <= warn < alarm <= %lu\r\n",
                        ADC_VREF_MV);
        }
    } else if ((strcmp(arg1, "LED") == 0) && (arg2 != NULL) && (arg3 != NULL)) {
        ManualLed(arg2, arg3);
    } else if (strcmp(arg1, "I2C") == 0) {
        /* I2C diagnostic: try to read TCA9539 config register */
        uint8_t cfg1;
        uint8_t out1;
        I2C_BB_Init();
        I2C_ScanAll();
        UART_Printf("Testing TCA9539 write=0x%02X, 7-bit=0x%02X...\r\n",
                    TCA9539_I2C_WRITE_ADDR, TCA9539_I2C_7BIT_ADDR);
        (void)TCA9539_WriteReg(TCA9539_REG_POL1, 0x00U);
        cfg1 = TCA9539_ReadReg(TCA9539_REG_CFG1);
        out1 = TCA9539_ReadReg(TCA9539_REG_OUT1);
        UART_Printf("TCA9539 CFG1=0x%02X (expect 0x1F), OUT1=0x%02X\r\n", cfg1, out1);
        if (cfg1 == 0x1FU) {
            UART_PutString("I2C OK - TCA9539 responding\r\n");
        } else {
            UART_PutString("I2C FAIL - check addr or wiring\r\n");
            UART_PutString("Official EVB TCA9539 should respond at 8-bit 0xE8 / 7-bit 0x74\r\n");
        }
    } else {
        UART_PutString("ERR unknown command, input HELP\r\n");
    }
}

static void ManualLed(const char *led, const char *state)
{
    uint8_t led_mask = 0U;
    uint8_t turn_on;

    if (strcmp(led, "R") == 0) {
        led_mask = LED_RED;
    } else if ((strcmp(led, "G") == 0) || (strcmp(led, "Y") == 0)) {
        led_mask = LED_GREEN;
    } else if (strcmp(led, "B") == 0) {
        led_mask = LED_BLUE;
    } else if (strcmp(led, "ALL") == 0) {
        led_mask = LED_ALL;
    } else {
        UART_PutString("ERR LED name: R/G/B/ALL\r\n");
        return;
    }

    if (strcmp(state, "ON") == 0) {
        turn_on = 1U;
    } else if (strcmp(state, "OFF") == 0) {
        turn_on = 0U;
    } else {
        UART_PutString("ERR LED state: ON/OFF\r\n");
        return;
    }

    if (turn_on != 0U) {
        LED_TurnOn(led_mask);
    } else {
        LED_TurnOff(led_mask);
    }

    UART_Printf("OK LED %s %s\r\n", led, state);
    UART_Printf("LED GPIO state mask=0x%02X (R=PA8 G=PC6 B=PA12)\r\n", g_led_state);
}


/* ====================================================================
 *  Main function
 * ==================================================================== */
int32_t main(void)
{
    uint32_t last_control_tick;
    uint32_t last_report_tick;

    /* Unlock write protection */
    LL_PERIPH_WE(LL_PERIPH_ALL);

    /* System clock: internal HRC, no PLL */
    App_ClkCfg();

    /* Set up SysTick for accurate 1ms interrupts (hardware timer timebase) */
    SysTick_Config(SystemCoreClock / 1000U);

    /* Initialize peripherals */
    App_UART_Init();

    /* Send test message immediately after UART init to verify serial works */
    UART_PutString("\r\n[BOOT] UART OK\r\n");

    App_LED_Init();
    UART_PutString("[BOOT] external GPIO LED init done\r\n");

    App_ADC_Init();
    UART_PutString("[BOOT] ADC init done\r\n");

    /* NOTE: Do NOT call LL_PERIPH_WP(LL_PERIPH_ALL) here.
     * I2C bit-bang needs continuous GPIO register access.
     * Re-enabling write protection causes HardFault on GPIO writes. */

    /* LED startup test: blink all 3 colors */
    LED_On(LED_RED);
    Sys_DelayMs(300U);
    LED_On(LED_GREEN);
    Sys_DelayMs(300U);
    LED_On(LED_BLUE);
    Sys_DelayMs(300U);
    LED_AllOff();
    Sys_DelayMs(100U);

    ControlTask100ms();
    PrintHelp();

    /* Initialize timing baselines from SysTick */
    last_control_tick = g_sys_tick_ms;
    last_report_tick  = g_sys_tick_ms;

    for (;;) {
        uint32_t now = g_sys_tick_ms;

        ProcessUart();

        /* Auto-submit partial UART command after 500ms idle (replaces idle tick counter) */
        if ((g_cmd_len > 0U) && (g_cmd_last_rx_tick != 0UL)) {
            if ((now - g_cmd_last_rx_tick) >= 500UL) {
                if (IsCompleteCommandWithoutEnter() != 0U) {
                    ProcessCommandBuffer();
                }
            }
        }

        /* Control task: runs every CONTROL_PERIOD_MS (100ms) real time */
        if ((now - last_control_tick) >= CONTROL_PERIOD_MS) {
            ControlTask100ms();
            last_control_tick += CONTROL_PERIOD_MS;
        }

        /* Periodic report: runs every g_period_ms when enabled */
        if (g_report_enable != 0U) {
            if ((now - last_report_tick) >= g_period_ms) {
                PrintData();
                last_report_tick += g_period_ms;
            }
        }

        /* Short sleep to reduce CPU usage; timing is driven by g_sys_tick_ms, not loop count */
        Sys_DelayMs(5UL);
    }
}

/*******************************************************************************
 * EOF
 ******************************************************************************/
