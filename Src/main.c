/**
 * @file main.c
 * @brief Main application entry point for the Krokomierz (Pedometer) project.
 *
 * This file implements the full application for the B-L4S5I-IOT01A board:
 * - System clock configuration (80 MHz via MSI + PLL)
 * - Peripheral initialization (I2C for LSM6DSL, SPI for ISM43362, UART for debug)
 * - Main loop: read accelerometer, count steps, publish via MQTT
 *
 * Target MCU: STM32L4S5VIT6 (Cortex-M4, 2MB Flash, 640KB SRAM)
 */

#include "main.h"
#include "config.h"
#include "pedometer.h"
#include "wifi_manager.h"
#include "mqtt_client.h"

#include <string.h>
#include <stdio.h>

/* BSP includes for on-board peripherals */
#include "stm32l4s5i_iot01_accelero.h"

/* ============================================================================
 * Private Variables
 * ============================================================================ */

/** @brief UART handle for debug output */
UART_HandleTypeDef huart1;

/** @brief I2C handle for LSM6DSL accelerometer */
I2C_HandleTypeDef hi2c2;

/** @brief SPI handle for ISM43362 Wi-Fi module */
SPI_HandleTypeDef hspi3;

/** @brief Pedometer algorithm state */
static PedometerState_t pedometer_state;

/** @brief MQTT client context */
static MQTTClient_t mqtt_client;

/** @brief Application state */
static AppState_t app_state = APP_STATE_INIT;

/** @brief Last published step count (for computing delta) */
static uint32_t last_published_steps = 0;

/** @brief Most recent raw accelerometer reading (x, y, z in milli-g) */
static int16_t last_accel_xyz[3] = {0, 0, 0};

/* ============================================================================
 * Private Function Prototypes
 * ============================================================================ */

static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C2_Init(void);
static void MX_SPI3_Init(void);
static void App_PublishData(void);

/* ============================================================================
 * Debug Output
 * ============================================================================ */

#if DEBUG_UART_ENABLED
static void Debug_Print(const char *msg)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 100);
}
#else
#define Debug_Print(msg) ((void)0)
#endif

/* ============================================================================
 * Main Application
 * ============================================================================ */

/**
 * @brief Application entry point.
 */
int main(void)
{
    /* Reset of all peripherals, initialize the Flash interface and the Systick */
    HAL_Init();

    /* Configure the system clock to 80 MHz */
    SystemClock_Config();

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_USART1_UART_Init();
    MX_I2C2_Init();
    MX_SPI3_Init();

    Debug_Print("\r\n=== Krokomierz STM32 - Pedometer Application ===\r\n");
    Debug_Print("[INIT] System clock: 80 MHz\r\n");

    /* Initialize the accelerometer (LSM6DSL via BSP) */
    if (BSP_ACCELERO_Init() != ACCELERO_OK) {
        Debug_Print("[INIT] ERROR: Accelerometer initialization failed!\r\n");
        Error_Handler();
    }
    Debug_Print("[INIT] Accelerometer (LSM6DSL) initialized.\r\n");

    /* Initialize the pedometer algorithm */
    Pedometer_Init(&pedometer_state);
    Debug_Print("[INIT] Pedometer algorithm initialized.\r\n");

    /* Initialize and connect Wi-Fi */
    app_state = APP_STATE_WIFI_CONNECTING;
    if (WiFi_Init() != 0) {
        Debug_Print("[INIT] ERROR: Wi-Fi module initialization failed!\r\n");
        Error_Handler();
    }

    if (WiFi_Connect(WIFI_SSID, WIFI_PASSWORD) != 0) {
        Debug_Print("[INIT] ERROR: Wi-Fi connection failed!\r\n");
        Error_Handler();
    }

    /* Connect to MQTT broker */
    app_state = APP_STATE_MQTT_CONNECTING;
    MQTT_Init(&mqtt_client);

    uint8_t mqtt_retries = 0;
    while (mqtt_retries < MQTT_MAX_RETRIES) {
        if (MQTT_Connect(&mqtt_client, MQTT_BROKER_IP, MQTT_BROKER_PORT, MQTT_CLIENT_ID) == 0) {
            break;
        }
        mqtt_retries++;
        Debug_Print("[INIT] MQTT connection retry...\r\n");
        HAL_Delay(MQTT_RETRY_DELAY_MS);
    }

    if (!MQTT_IsConnected(&mqtt_client)) {
        Debug_Print("[INIT] ERROR: MQTT connection failed after all retries!\r\n");
        Error_Handler();
    }

    /* Publish online status (plain text, as expected by the dashboard) */
    MQTT_Publish(&mqtt_client, MQTT_TOPIC_STATUS, "online", MQTT_QOS);

    app_state = APP_STATE_RUNNING;
    Debug_Print("[INIT] Application running. Reading accelerometer...\r\n");

    /* Timing variables */
    uint32_t last_accel_read = HAL_GetTick();
    uint32_t last_publish    = HAL_GetTick();
    uint32_t last_ping       = HAL_GetTick();

    /* ======================================================================
     * Main Loop
     * ====================================================================== */
    while (1) {
        uint32_t now = HAL_GetTick();

        /* --- Read accelerometer at configured sample rate --- */
        if ((now - last_accel_read) >= ACCELERO_READ_INTERVAL_MS) {
            last_accel_read = now;

            int16_t accel_data[3]; /* x, y, z in milli-g */
            BSP_ACCELERO_AccGetXYZ(accel_data);

            /* Store raw XYZ for publishing */
            last_accel_xyz[0] = accel_data[0];
            last_accel_xyz[1] = accel_data[1];
            last_accel_xyz[2] = accel_data[2];

            /* Process sample through pedometer algorithm */
            Pedometer_ProcessSample(&pedometer_state,
                                    accel_data[0],
                                    accel_data[1],
                                    accel_data[2]);
        }

        /* --- Publish MQTT data at configured interval --- */
        if ((now - last_publish) >= PUBLISH_INTERVAL_MS) {
            last_publish = now;
            App_PublishData();
        }

        /* --- MQTT keep-alive ping (every keepalive/2 seconds) --- */
        if ((now - last_ping) >= (mqtt_client.keepalive_s * 500u)) {
            last_ping = now;
            if (MQTT_IsConnected(&mqtt_client)) {
                MQTT_Ping(&mqtt_client);
            }
        }

        /* --- Check connectivity and attempt reconnection if needed --- */
        if (!WiFi_IsConnected()) {
            Debug_Print("[MAIN] Wi-Fi disconnected! Attempting reconnection...\r\n");
            WiFi_Connect(WIFI_SSID, WIFI_PASSWORD);
        }

        if (!MQTT_IsConnected(&mqtt_client) && WiFi_IsConnected()) {
            Debug_Print("[MAIN] MQTT disconnected! Attempting reconnection...\r\n");
            MQTT_Init(&mqtt_client);
            MQTT_Connect(&mqtt_client, MQTT_BROKER_IP, MQTT_BROKER_PORT, MQTT_CLIENT_ID);
        }
    }
}

/* ============================================================================
 * Private Functions
 * ============================================================================ */

/**
 * @brief Publish pedometer and accelerometer data via MQTT.
 */
static void App_PublishData(void)
{
    if (!MQTT_IsConnected(&mqtt_client)) return;

    char payload[128];

    /* Publish step count with schema expected by dashboard:
     * step_count = steps since last publish, total_steps = cumulative */
    uint32_t total_steps = Pedometer_GetStepCount(&pedometer_state);
    uint32_t step_count = total_steps - last_published_steps;
    last_published_steps = total_steps;

    snprintf(payload, sizeof(payload),
             "{\"step_count\":%lu,\"total_steps\":%lu}",
             (unsigned long)step_count, (unsigned long)total_steps);
    MQTT_Publish(&mqtt_client, MQTT_TOPIC_STEPS, payload, MQTT_QOS);

    /* Publish raw accelerometer XYZ (milli-g) as expected by dashboard */
    snprintf(payload, sizeof(payload),
             "{\"x\":%d,\"y\":%d,\"z\":%d}",
             (int)last_accel_xyz[0], (int)last_accel_xyz[1], (int)last_accel_xyz[2]);
    MQTT_Publish(&mqtt_client, MQTT_TOPIC_ACCEL, payload, MQTT_QOS);

    /* Toggle LED to indicate activity */
    HAL_GPIO_TogglePin(LED2_GPIO_PORT, LED2_PIN);
}

/* ============================================================================
 * System Clock Configuration
 * ============================================================================ */

/**
 * @brief Configure the system clock to 80 MHz.
 *
 * Clock tree: MSI (4 MHz) -> PLL -> SYSCLK (80 MHz)
 * PLL configuration: PLLM=1, PLLN=40, PLLR=2 => 4*40/2 = 80 MHz
 * Flash latency: 4 wait states for 80 MHz
 * APB1/APB2: 80 MHz (no prescaler)
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

    /* Configure the main internal regulator output voltage */
    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK) {
        Error_Handler();
    }

    /* Initializes the MSI oscillator and PLL */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
    RCC_OscInitStruct.MSIState       = RCC_MSI_ON;
    RCC_OscInitStruct.MSICalibrationValue = 0;
    RCC_OscInitStruct.MSIClockRange  = RCC_MSIRANGE_6; /* 4 MHz */
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_MSI;
    RCC_OscInitStruct.PLL.PLLM       = 1;
    RCC_OscInitStruct.PLL.PLLN       = 40;
    RCC_OscInitStruct.PLL.PLLP       = RCC_PLLP_DIV7;
    RCC_OscInitStruct.PLL.PLLQ       = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR       = RCC_PLLR_DIV2;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    /* Initialize the CPU, AHB and APB buses clocks */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        Error_Handler();
    }

    /* Configure USART1 clock source */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK2;

    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
        Error_Handler();
    }
}

/* ============================================================================
 * Peripheral Initialization
 * ============================================================================ */

/**
 * @brief GPIO initialization.
 *
 * Configures LED2 pin (PB14) as output for status indication.
 */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO clocks */
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Configure LED2 pin */
    HAL_GPIO_WritePin(LED2_GPIO_PORT, LED2_PIN, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin   = LED2_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED2_GPIO_PORT, &GPIO_InitStruct);
}

/**
 * @brief USART1 initialization for debug console.
 *
 * Configured for 115200 baud, 8N1.
 */
static void MX_USART1_UART_Init(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();

    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = DEBUG_UART_BAUDRATE;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart1) != HAL_OK) {
        Error_Handler();
    }
}

/**
 * @brief I2C2 initialization for LSM6DSL accelerometer.
 *
 * I2C2 is used by the BSP to communicate with the on-board sensors.
 */
static void MX_I2C2_Init(void)
{
    __HAL_RCC_I2C2_CLK_ENABLE();

    hi2c2.Instance              = I2C2;
    hi2c2.Init.Timing           = 0x10909CEC; /* 100 kHz with 80 MHz clock */
    hi2c2.Init.OwnAddress1      = 0;
    hi2c2.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
    hi2c2.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
    hi2c2.Init.OwnAddress2      = 0;
    hi2c2.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
    hi2c2.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c2) != HAL_OK) {
        Error_Handler();
    }
}

/**
 * @brief SPI3 initialization for ISM43362 Wi-Fi module.
 *
 * SPI3 is used by the BSP to communicate with the Wi-Fi module.
 */
static void MX_SPI3_Init(void)
{
    __HAL_RCC_SPI3_CLK_ENABLE();

    hspi3.Instance               = SPI3;
    hspi3.Init.Mode              = SPI_MODE_MASTER;
    hspi3.Init.Direction         = SPI_DIRECTION_2LINES;
    hspi3.Init.DataSize          = SPI_DATASIZE_16BIT;
    hspi3.Init.CLKPolarity       = SPI_POLARITY_LOW;
    hspi3.Init.CLKPhase          = SPI_PHASE_1EDGE;
    hspi3.Init.NSS               = SPI_NSS_SOFT;
    hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8; /* 10 MHz */
    hspi3.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    hspi3.Init.TIMode            = SPI_TIMODE_DISABLE;
    hspi3.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;

    if (HAL_SPI_Init(&hspi3) != HAL_OK) {
        Error_Handler();
    }
}

/* ============================================================================
 * Utility Functions
 * ============================================================================ */

uint32_t GetTick_ms(void)
{
    return HAL_GetTick();
}

/**
 * @brief Error handler. Enters infinite loop with fast LED blink.
 */
void Error_Handler(void)
{
    Debug_Print("[ERROR] Fatal error occurred. System halted.\r\n");

    __disable_irq();
    while (1) {
        HAL_GPIO_TogglePin(LED2_GPIO_PORT, LED2_PIN);
        /* Simple delay without HAL (interrupts are disabled) */
        for (volatile uint32_t i = 0; i < 500000; i++) {
            __NOP();
        }
    }
}
