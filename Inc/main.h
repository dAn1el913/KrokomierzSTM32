/**
 * @file main.h
 * @brief Main application header for the Krokomierz (Pedometer) project.
 *
 * Contains system includes, function prototypes for system initialization,
 * and extern declarations used across the application.
 */

#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ----------------------------------------------------------------- */
#include "stm32l4xx_hal.h"
#include "config.h"

/* Exported types ----------------------------------------------------------- */

/** @brief Application state enumeration */
typedef enum {
    APP_STATE_INIT = 0,
    APP_STATE_WIFI_CONNECTING,
    APP_STATE_MQTT_CONNECTING,
    APP_STATE_RUNNING,
    APP_STATE_ERROR
} AppState_t;

/* Exported constants ------------------------------------------------------- */

/* LED definitions for B-L4S5I-IOT01A board */
#define LED2_PIN                    GPIO_PIN_14
#define LED2_GPIO_PORT              GPIOB

/* Exported macros ---------------------------------------------------------- */

/* Exported variables ------------------------------------------------------- */
extern UART_HandleTypeDef huart1;
extern I2C_HandleTypeDef  hi2c2;
extern SPI_HandleTypeDef  hspi3;

/* Exported function prototypes --------------------------------------------- */

/**
 * @brief Configure the system clock to 80 MHz using MSI + PLL.
 */
void SystemClock_Config(void);

/**
 * @brief Application error handler. Enters infinite loop with LED indication.
 */
void Error_Handler(void);

/**
 * @brief Get the current system tick in milliseconds.
 * @return Current tick value from HAL_GetTick().
 */
uint32_t GetTick_ms(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
