/**
 * @file config.h
 * @brief Configuration parameters for the Krokomierz (Pedometer) application.
 *
 * This file contains all user-configurable parameters including Wi-Fi credentials,
 * MQTT broker settings, pedometer algorithm thresholds, and timing intervals.
 * Modify these values to match your deployment environment.
 */

#ifndef CONFIG_H
#define CONFIG_H

/* ============================================================================
 * Wi-Fi Configuration
 * ============================================================================ */

/** @brief Wi-Fi network SSID */
#define WIFI_SSID                   "YourNetworkSSID"

/** @brief Wi-Fi network password */
#define WIFI_PASSWORD               "YourNetworkPassword"

/** @brief Wi-Fi security type: 0=Open, 1=WEP, 2=WPA2 */
#define WIFI_SECURITY_TYPE          2

/** @brief Maximum number of Wi-Fi connection retry attempts */
#define WIFI_MAX_RETRIES            10

/** @brief Delay between Wi-Fi retry attempts in milliseconds */
#define WIFI_RETRY_DELAY_MS         2000

/* ============================================================================
 * MQTT Broker Configuration
 * ============================================================================ */

/** @brief MQTT broker IP address */
#define MQTT_BROKER_IP              "192.168.1.100"

/** @brief MQTT broker port (default: 1883 for unencrypted) */
#define MQTT_BROKER_PORT            1883

/** @brief MQTT client identifier */
#define MQTT_CLIENT_ID              "krokomierz_stm32"

/** @brief MQTT keep-alive interval in seconds */
#define MQTT_KEEPALIVE_S            60

/** @brief MQTT topic for step count data */
#define MQTT_TOPIC_STEPS            "krokomierz/steps"

/** @brief MQTT topic for raw accelerometer data */
#define MQTT_TOPIC_ACCEL            "krokomierz/accel"

/** @brief MQTT topic for device status (online/offline) */
#define MQTT_TOPIC_STATUS           "krokomierz/status"

/** @brief MQTT QoS level for publishing (0, 1, or 2) */
#define MQTT_QOS                    0

/** @brief MQTT username for broker authentication (empty string to disable) */
#define MQTT_USERNAME               ""

/** @brief MQTT password for broker authentication (empty string to disable) */
#define MQTT_PASSWORD               ""

/** @brief Maximum number of MQTT connection retry attempts */
#define MQTT_MAX_RETRIES            5

/** @brief Delay between MQTT reconnection attempts in milliseconds */
#define MQTT_RETRY_DELAY_MS         3000

/* ============================================================================
 * Pedometer Algorithm Configuration
 * ============================================================================ */

/**
 * @brief Step detection threshold (in milli-g units).
 * Acceleration magnitude peaks above this value are considered potential steps.
 * Typical range: 200-500 mg depending on user and mounting position.
 */
#define PEDOMETER_THRESHOLD_MG      300

/**
 * @brief Minimum time between two consecutive steps in milliseconds.
 * Used for debouncing to avoid false step detection.
 * Human walking cadence: ~250ms (fast) to ~700ms (slow) per step.
 */
#define PEDOMETER_DEBOUNCE_MS       250

/**
 * @brief Low-pass filter coefficient (alpha) scaled by 1000.
 * Value between 0-1000 where 1000 = no filtering, lower = more smoothing.
 * Recommended: 200-400 for good noise rejection while preserving step peaks.
 */
#define PEDOMETER_FILTER_ALPHA      300

/**
 * @brief Accelerometer sampling rate in Hz.
 * Must match the ODR (Output Data Rate) configured on the LSM6DSL sensor.
 */
#define ACCELERO_SAMPLE_RATE_HZ     50

/* ============================================================================
 * Application Timing Configuration
 * ============================================================================ */

/** @brief Interval for publishing MQTT data in milliseconds */
#define PUBLISH_INTERVAL_MS         5000

/** @brief Interval for reading accelerometer in milliseconds (1000/SAMPLE_RATE) */
#define ACCELERO_READ_INTERVAL_MS   (1000 / ACCELERO_SAMPLE_RATE_HZ)

/** @brief LED blink duration for status indication in milliseconds */
#define LED_BLINK_MS                100

/* ============================================================================
 * Debug Configuration
 * ============================================================================ */

/** @brief Enable UART debug output (1=enabled, 0=disabled) */
#define DEBUG_UART_ENABLED          1

/** @brief UART baud rate for debug console */
#define DEBUG_UART_BAUDRATE         115200

#endif /* CONFIG_H */
