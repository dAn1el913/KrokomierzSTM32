/**
 * @file mqtt_client.h
 * @brief MQTT 3.1.1 client interface for the Krokomierz application.
 *
 * Provides functions for connecting to an MQTT broker, publishing messages,
 * and managing the connection. Uses Paho Embedded C MQTTPacket library for
 * packet serialization and the ISM43362 Wi-Fi module for TCP transport.
 */

#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

/** @brief Maximum MQTT packet buffer size */
#define MQTT_TX_BUFFER_SIZE     256
#define MQTT_RX_BUFFER_SIZE     256

/* ============================================================================
 * Data Structures
 * ============================================================================ */

/** @brief MQTT connection state */
typedef enum {
    MQTT_STATE_DISCONNECTED = 0,
    MQTT_STATE_CONNECTING,
    MQTT_STATE_CONNECTED,
    MQTT_STATE_ERROR
} MQTTState_t;

/** @brief MQTT client context */
typedef struct {
    MQTTState_t state;                      /**< Current connection state */
    uint8_t     socket;                     /**< TCP socket handle */
    uint8_t     tx_buf[MQTT_TX_BUFFER_SIZE]; /**< Transmit buffer */
    uint8_t     rx_buf[MQTT_RX_BUFFER_SIZE]; /**< Receive buffer */
    uint16_t    packet_id;                  /**< Incrementing packet identifier */
    uint32_t    last_activity;              /**< Timestamp of last send/recv */
    uint16_t    keepalive_s;                /**< Keep-alive interval in seconds */
} MQTTClient_t;

/* ============================================================================
 * Public API
 * ============================================================================ */

/**
 * @brief Initialize the MQTT client.
 *
 * Resets internal state and prepares buffers.
 *
 * @param client Pointer to MQTT client context.
 */
void MQTT_Init(MQTTClient_t *client);

/**
 * @brief Connect to an MQTT broker.
 *
 * Opens a TCP connection to the broker and sends MQTT CONNECT packet.
 * Waits for CONNACK response.
 *
 * @param client    Pointer to MQTT client context.
 * @param broker_ip Broker IP address string (e.g., "192.168.1.100").
 * @param port      Broker port number.
 * @param client_id MQTT client identifier string.
 * @return 0 on success, negative error code on failure.
 */
int8_t MQTT_Connect(MQTTClient_t *client, const char *broker_ip, uint16_t port, const char *client_id);

/**
 * @brief Publish a message to an MQTT topic.
 *
 * Serializes and sends an MQTT PUBLISH packet.
 *
 * @param client  Pointer to MQTT client context.
 * @param topic   Topic string to publish to.
 * @param payload Message payload string.
 * @param qos     Quality of Service level (0, 1, or 2).
 * @return 0 on success, negative error code on failure.
 */
int8_t MQTT_Publish(MQTTClient_t *client, const char *topic, const char *payload, uint8_t qos);

/**
 * @brief Disconnect from the MQTT broker.
 *
 * Sends MQTT DISCONNECT packet and closes TCP connection.
 *
 * @param client Pointer to MQTT client context.
 * @return 0 on success, negative error code on failure.
 */
int8_t MQTT_Disconnect(MQTTClient_t *client);

/**
 * @brief Check if the MQTT client is connected.
 *
 * @param client Pointer to MQTT client context.
 * @return 1 if connected, 0 otherwise.
 */
uint8_t MQTT_IsConnected(const MQTTClient_t *client);

/**
 * @brief Send MQTT PINGREQ to keep the connection alive.
 *
 * Should be called periodically (less than keepalive interval).
 *
 * @param client Pointer to MQTT client context.
 * @return 0 on success, negative error code on failure.
 */
int8_t MQTT_Ping(MQTTClient_t *client);

#ifdef __cplusplus
}
#endif

#endif /* MQTT_CLIENT_H */
