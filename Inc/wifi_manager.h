/**
 * @file wifi_manager.h
 * @brief Wi-Fi connection manager interface for ISM43362 module.
 *
 * Provides functions for initializing the Wi-Fi module, connecting to
 * a network, checking connection status, and managing the TCP/IP stack
 * on the B-L4S5I-IOT01A board.
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================================================================
 * Data Structures
 * ============================================================================ */

/** @brief Wi-Fi connection status */
typedef enum {
    WIFI_STATUS_DISCONNECTED = 0,
    WIFI_STATUS_CONNECTING,
    WIFI_STATUS_CONNECTED,
    WIFI_STATUS_ERROR
} WiFiStatus_t;

/** @brief Wi-Fi connection information */
typedef struct {
    WiFiStatus_t status;          /**< Current connection status */
    uint8_t      ip_addr[4];      /**< Assigned IP address */
    uint8_t      gateway[4];      /**< Gateway address */
    uint8_t      netmask[4];      /**< Subnet mask */
    int8_t       rssi;            /**< Signal strength (dBm) */
    uint8_t      retry_count;     /**< Number of connection attempts */
} WiFiInfo_t;

/* ============================================================================
 * Public API
 * ============================================================================ */

/**
 * @brief Initialize the Wi-Fi module (ISM43362).
 *
 * Configures the SPI interface and powers up the Wi-Fi module.
 *
 * @return 0 on success, negative error code on failure.
 */
int8_t WiFi_Init(void);

/**
 * @brief Connect to a Wi-Fi network.
 *
 * Attempts to connect with retry logic as configured in config.h.
 *
 * @param ssid     Network SSID string.
 * @param password Network password string.
 * @return 0 on success, negative error code on failure.
 */
int8_t WiFi_Connect(const char *ssid, const char *password);

/**
 * @brief Get the assigned IP address as a string.
 *
 * @param ip_str Buffer to receive the IP string (min 16 bytes).
 * @return 0 on success, -1 if not connected.
 */
int8_t WiFi_GetIP(char *ip_str);

/**
 * @brief Check if Wi-Fi is currently connected.
 *
 * @return 1 if connected, 0 otherwise.
 */
uint8_t WiFi_IsConnected(void);

/**
 * @brief Disconnect from the current Wi-Fi network.
 *
 * @return 0 on success, negative error code on failure.
 */
int8_t WiFi_Disconnect(void);

/**
 * @brief Get detailed Wi-Fi connection information.
 *
 * @param info Pointer to WiFiInfo_t structure to fill.
 * @return 0 on success, negative error code on failure.
 */
int8_t WiFi_GetInfo(WiFiInfo_t *info);

/**
 * @brief Open a TCP socket connection.
 *
 * @param host   Remote host IP address string (e.g., "192.168.1.100").
 * @param port   Remote port number.
 * @param socket Pointer to receive the socket handle.
 * @return 0 on success, negative error code on failure.
 */
int8_t WiFi_TCP_Open(const char *host, uint16_t port, uint8_t *socket);

/**
 * @brief Send data over an open TCP socket.
 *
 * @param socket Socket handle.
 * @param data   Pointer to data buffer.
 * @param len    Number of bytes to send.
 * @return Number of bytes sent, or negative error code.
 */
int16_t WiFi_TCP_Send(uint8_t socket, const uint8_t *data, uint16_t len);

/**
 * @brief Receive data from an open TCP socket.
 *
 * @param socket  Socket handle.
 * @param buf     Pointer to receive buffer.
 * @param buf_len Maximum bytes to receive.
 * @param timeout Timeout in milliseconds (0 = non-blocking).
 * @return Number of bytes received, 0 if no data, negative on error.
 */
int16_t WiFi_TCP_Recv(uint8_t socket, uint8_t *buf, uint16_t buf_len, uint32_t timeout);

/**
 * @brief Close a TCP socket connection.
 *
 * @param socket Socket handle to close.
 * @return 0 on success, negative error code on failure.
 */
int8_t WiFi_TCP_Close(uint8_t socket);

#ifdef __cplusplus
}
#endif

#endif /* WIFI_MANAGER_H */
