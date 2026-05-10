/**
 * @file wifi_manager.c
 * @brief Wi-Fi connection manager implementation for ISM43362 module.
 *
 * Implements Wi-Fi initialization, connection with retry logic,
 * status monitoring, and TCP socket operations using the ISM43362
 * BSP (Board Support Package) driver on the B-L4S5I-IOT01A board.
 */

#include "wifi_manager.h"
#include "config.h"
#include "main.h"

#include <string.h>
#include <stdio.h>

/* ISM43362 Wi-Fi module BSP includes */
#include "stm32l4s5i_iot01_wifi.h"

/* ============================================================================
 * Private Variables
 * ============================================================================ */

/** @brief Current Wi-Fi connection information */
static WiFiInfo_t wifi_info;

/** @brief Flag indicating module has been initialized */
static uint8_t wifi_initialized = 0;

/* ============================================================================
 * Private Functions
 * ============================================================================ */

/**
 * @brief Debug print helper (UART output when debug is enabled).
 */
#if DEBUG_UART_ENABLED
extern UART_HandleTypeDef huart1;
static void WiFi_DebugPrint(const char *msg)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 100);
}
#else
#define WiFi_DebugPrint(msg) ((void)0)
#endif

/* ============================================================================
 * Public API Implementation
 * ============================================================================ */

int8_t WiFi_Init(void)
{
    WIFI_Status_t status;

    WiFi_DebugPrint("[WiFi] Initializing ISM43362 module...\r\n");

    /* Initialize the Wi-Fi module via BSP */
    status = WIFI_Init();

    if (status != WIFI_STATUS_OK) {
        WiFi_DebugPrint("[WiFi] ERROR: Module initialization failed.\r\n");
        wifi_info.status = WIFI_STATUS_ERROR;
        return -1;
    }

    wifi_initialized = 1;
    wifi_info.status = WIFI_STATUS_DISCONNECTED;
    wifi_info.retry_count = 0;

    WiFi_DebugPrint("[WiFi] Module initialized successfully.\r\n");

    return 0;
}

int8_t WiFi_Connect(const char *ssid, const char *password)
{
    WIFI_Status_t status;
    uint8_t attempts = 0;

    if (!wifi_initialized) {
        WiFi_DebugPrint("[WiFi] ERROR: Module not initialized.\r\n");
        return -1;
    }

    if (ssid == NULL || password == NULL) {
        return -2;
    }

    wifi_info.status = WIFI_STATUS_CONNECTING;
    WiFi_DebugPrint("[WiFi] Connecting to network: ");
    WiFi_DebugPrint(ssid);
    WiFi_DebugPrint("\r\n");

    /* Connection retry loop */
    while (attempts < WIFI_MAX_RETRIES) {
        status = WIFI_Connect(ssid, password, (WIFI_Ecn_t)WIFI_SECURITY_TYPE);

        if (status == WIFI_STATUS_OK) {
            /* Connection successful - retrieve IP address */
            uint8_t ip[4];
            if (WIFI_GetIP_Address(ip) == WIFI_STATUS_OK) {
                memcpy(wifi_info.ip_addr, ip, 4);
            }

            wifi_info.status = WIFI_STATUS_CONNECTED;
            wifi_info.retry_count = attempts;

            char msg[64];
            snprintf(msg, sizeof(msg), "[WiFi] Connected! IP: %d.%d.%d.%d\r\n",
                     wifi_info.ip_addr[0], wifi_info.ip_addr[1],
                     wifi_info.ip_addr[2], wifi_info.ip_addr[3]);
            WiFi_DebugPrint(msg);

            return 0;
        }

        attempts++;
        char msg[48];
        snprintf(msg, sizeof(msg), "[WiFi] Attempt %d/%d failed, retrying...\r\n",
                 attempts, WIFI_MAX_RETRIES);
        WiFi_DebugPrint(msg);

        HAL_Delay(WIFI_RETRY_DELAY_MS);
    }

    /* All retries exhausted */
    wifi_info.status = WIFI_STATUS_ERROR;
    wifi_info.retry_count = attempts;
    WiFi_DebugPrint("[WiFi] ERROR: Connection failed after all retries.\r\n");

    return -3;
}

int8_t WiFi_GetIP(char *ip_str)
{
    if (ip_str == NULL) return -1;

    if (wifi_info.status != WIFI_STATUS_CONNECTED) {
        return -1;
    }

    snprintf(ip_str, 16, "%d.%d.%d.%d",
             wifi_info.ip_addr[0], wifi_info.ip_addr[1],
             wifi_info.ip_addr[2], wifi_info.ip_addr[3]);

    return 0;
}

uint8_t WiFi_IsConnected(void)
{
    return (wifi_info.status == WIFI_STATUS_CONNECTED) ? 1 : 0;
}

int8_t WiFi_Disconnect(void)
{
    if (!wifi_initialized) return -1;

    WIFI_Status_t status = WIFI_Disconnect();

    if (status == WIFI_STATUS_OK) {
        wifi_info.status = WIFI_STATUS_DISCONNECTED;
        WiFi_DebugPrint("[WiFi] Disconnected.\r\n");
        return 0;
    }

    return -1;
}

int8_t WiFi_GetInfo(WiFiInfo_t *info)
{
    if (info == NULL) return -1;

    memcpy(info, &wifi_info, sizeof(WiFiInfo_t));
    return 0;
}

int8_t WiFi_TCP_Open(const char *host, uint16_t port, uint8_t *socket)
{
    if (!WiFi_IsConnected() || host == NULL || socket == NULL) {
        return -1;
    }

    char msg[64];
    snprintf(msg, sizeof(msg), "[WiFi] Opening TCP connection to %s:%d\r\n", host, port);
    WiFi_DebugPrint(msg);

    /* Use ISM43362 socket API to open TCP connection.
     * The BSP provides WIFI_OpenClientConnection for TCP sockets.
     *
     * NOTE: This implementation always uses socket 0. The ISM43362 supports
     * sockets 0-3, but only a single TCP connection is used here for MQTT.
     * If the previous socket was not cleanly closed (e.g., link-layer drop),
     * reopening socket 0 may fail. Callers should ensure WiFi_TCP_Close() is
     * called before retrying, or reinitialize the Wi-Fi module if the socket
     * is stuck. A future improvement could add a socket allocator to manage
     * multiple concurrent connections. */
    WIFI_Status_t status = WIFI_OpenClientConnection(
        0,                         /* Socket number - always 0 (single-socket design) */
        WIFI_TCP_PROTOCOL,         /* TCP protocol */
        "",                        /* Local hostname (unused for client) */
        (uint8_t *)host,           /* Remote host IP */
        port,                      /* Remote port */
        0                          /* Local port (auto-assign) */
    );

    if (status != WIFI_STATUS_OK) {
        WiFi_DebugPrint("[WiFi] ERROR: TCP connection failed.\r\n");
        return -2;
    }

    *socket = 0; /* Using socket 0 */
    WiFi_DebugPrint("[WiFi] TCP connection established.\r\n");

    return 0;
}

int16_t WiFi_TCP_Send(uint8_t socket, const uint8_t *data, uint16_t len)
{
    if (!WiFi_IsConnected() || data == NULL || len == 0) {
        return -1;
    }

    uint16_t sent = 0;
    WIFI_Status_t status = WIFI_SendData(socket, (uint8_t *)data, len, &sent, 5000);

    if (status != WIFI_STATUS_OK) {
        WiFi_DebugPrint("[WiFi] ERROR: TCP send failed.\r\n");
        return -2;
    }

    return (int16_t)sent;
}

int16_t WiFi_TCP_Recv(uint8_t socket, uint8_t *buf, uint16_t buf_len, uint32_t timeout)
{
    if (!WiFi_IsConnected() || buf == NULL || buf_len == 0) {
        return -1;
    }

    uint16_t received = 0;
    WIFI_Status_t status = WIFI_ReceiveData(socket, buf, buf_len, &received, timeout);

    if (status != WIFI_STATUS_OK) {
        return -2;
    }

    return (int16_t)received;
}

int8_t WiFi_TCP_Close(uint8_t socket)
{
    WIFI_Status_t status = WIFI_CloseClientConnection(socket);

    if (status != WIFI_STATUS_OK) {
        WiFi_DebugPrint("[WiFi] ERROR: TCP close failed.\r\n");
        return -1;
    }

    WiFi_DebugPrint("[WiFi] TCP connection closed.\r\n");
    return 0;
}
