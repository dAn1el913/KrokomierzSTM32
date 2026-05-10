/**
 * @file mqtt_client.c
 * @brief MQTT 3.1.1 client implementation using Paho Embedded C MQTTPacket.
 *
 * Implements MQTT CONNECT, PUBLISH, PINGREQ, and DISCONNECT operations.
 * Uses the Paho Embedded C MQTTPacket library for packet serialization/
 * deserialization and the Wi-Fi manager's TCP socket API for transport.
 */

#include "mqtt_client.h"
#include "wifi_manager.h"
#include "config.h"
#include "main.h"

#include <string.h>
#include <stdio.h>

/* Paho Embedded C MQTTPacket includes */
#include "MQTTPacket.h"
#include "MQTTConnect.h"
#include "MQTTFormat.h"

/* Forward declaration for PUBACK deserialization (defined in MQTTPublishClient.c) */
extern int MQTTDeserialize_puback(unsigned char *packettype, unsigned char *dup,
                                   unsigned short *packetid,
                                   unsigned char *buf, int buflen);

/* Forward declaration for PUBLISH serialization (defined in MQTTPublishClient.c) */
extern int MQTTSerialize_publish(unsigned char *buf, int buflen,
                                  unsigned char dup, unsigned char qos, unsigned char retained,
                                  unsigned short packetid, MQTTString topicName,
                                  unsigned char *payload, int payloadlen);

/* ============================================================================
 * Private Helpers
 * ============================================================================ */

#if DEBUG_UART_ENABLED
extern UART_HandleTypeDef huart1;
static void MQTT_DebugPrint(const char *msg)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), 100);
}
#else
#define MQTT_DebugPrint(msg) ((void)0)
#endif

/**
 * @brief Send raw data over the TCP transport.
 *
 * @param client Pointer to MQTT client context.
 * @param data   Data buffer to send.
 * @param len    Number of bytes to send.
 * @return Number of bytes sent, or negative on error.
 */
static int16_t mqtt_transport_send(MQTTClient_t *client, uint8_t *data, uint16_t len)
{
    return WiFi_TCP_Send(client->socket, data, len);
}

/**
 * @brief Receive raw data from the TCP transport.
 *
 * @param client  Pointer to MQTT client context.
 * @param buf     Buffer to receive into.
 * @param buf_len Maximum bytes to receive.
 * @param timeout Timeout in milliseconds.
 * @return Number of bytes received, or negative on error.
 */
static int16_t mqtt_transport_recv(MQTTClient_t *client, uint8_t *buf, uint16_t buf_len, uint32_t timeout)
{
    return WiFi_TCP_Recv(client->socket, buf, buf_len, timeout);
}

/* ============================================================================
 * Public API Implementation
 * ============================================================================ */

void MQTT_Init(MQTTClient_t *client)
{
    if (client == NULL) return;

    memset(client, 0, sizeof(MQTTClient_t));
    client->state       = MQTT_STATE_DISCONNECTED;
    client->packet_id   = 1;
    client->keepalive_s = MQTT_KEEPALIVE_S;
}

int8_t MQTT_Connect(MQTTClient_t *client, const char *broker_ip, uint16_t port, const char *client_id)
{
    if (client == NULL || broker_ip == NULL || client_id == NULL) {
        return -1;
    }

    MQTT_DebugPrint("[MQTT] Connecting to broker...\r\n");
    client->state = MQTT_STATE_CONNECTING;

    /* Step 1: Open TCP connection to the broker */
    int8_t ret = WiFi_TCP_Open(broker_ip, port, &client->socket);
    if (ret != 0) {
        MQTT_DebugPrint("[MQTT] ERROR: TCP connection to broker failed.\r\n");
        client->state = MQTT_STATE_ERROR;
        return -2;
    }

    /* Step 2: Construct MQTT CONNECT packet using Paho MQTTPacket */
    MQTTPacket_connectData connect_options = MQTTPacket_connectData_initializer;
    connect_options.clientID.cstring     = (char *)client_id;
    connect_options.keepAliveInterval    = client->keepalive_s;
    connect_options.cleansession         = 1;
    connect_options.MQTTVersion          = 4; /* MQTT 3.1.1 */

    /* Configure Last Will and Testament (LWT) so broker publishes "offline"
     * to the status topic when the device disconnects unexpectedly. */
    connect_options.willFlag = 1;
    connect_options.will.topicName.cstring = MQTT_TOPIC_STATUS;
    connect_options.will.message.cstring   = "offline";
    connect_options.will.qos               = 1;
    connect_options.will.retained           = 1;

    /* Configure username/password authentication if credentials are set.
     * Leave empty strings in config.h to disable authentication. */
    if (MQTT_USERNAME[0] != '\0') {
        connect_options.username.cstring = MQTT_USERNAME;
        connect_options.password.cstring = MQTT_PASSWORD;
    }

    /* Serialize the CONNECT packet into tx_buf */
    int serialize_len = MQTTSerialize_connect(
        client->tx_buf,
        MQTT_TX_BUFFER_SIZE,
        &connect_options
    );

    if (serialize_len <= 0) {
        MQTT_DebugPrint("[MQTT] ERROR: Failed to serialize CONNECT packet.\r\n");
        WiFi_TCP_Close(client->socket);
        client->state = MQTT_STATE_ERROR;
        return -3;
    }

    /* Step 3: Send CONNECT packet over TCP */
    int16_t sent = mqtt_transport_send(client, client->tx_buf, (uint16_t)serialize_len);
    if (sent <= 0) {
        MQTT_DebugPrint("[MQTT] ERROR: Failed to send CONNECT packet.\r\n");
        WiFi_TCP_Close(client->socket);
        client->state = MQTT_STATE_ERROR;
        return -4;
    }

    /* Step 4: Wait for CONNACK response */
    int16_t recv_len = mqtt_transport_recv(client, client->rx_buf, MQTT_RX_BUFFER_SIZE, 5000);
    if (recv_len <= 0) {
        MQTT_DebugPrint("[MQTT] ERROR: No CONNACK received.\r\n");
        WiFi_TCP_Close(client->socket);
        client->state = MQTT_STATE_ERROR;
        return -5;
    }

    /* Step 5: Deserialize CONNACK */
    unsigned char session_present;
    unsigned char connack_rc;

    if (MQTTDeserialize_connack(&session_present, &connack_rc,
                                 client->rx_buf, (int)recv_len) != 1) {
        MQTT_DebugPrint("[MQTT] ERROR: Invalid CONNACK response.\r\n");
        WiFi_TCP_Close(client->socket);
        client->state = MQTT_STATE_ERROR;
        return -6;
    }

    if (connack_rc != 0) {
        char msg[48];
        snprintf(msg, sizeof(msg), "[MQTT] ERROR: CONNACK rc=%d\r\n", connack_rc);
        MQTT_DebugPrint(msg);
        WiFi_TCP_Close(client->socket);
        client->state = MQTT_STATE_ERROR;
        return -7;
    }

    /* Connection successful */
    client->state = MQTT_STATE_CONNECTED;
    client->last_activity = HAL_GetTick();
    MQTT_DebugPrint("[MQTT] Connected to broker successfully.\r\n");

    return 0;
}

int8_t MQTT_Publish(MQTTClient_t *client, const char *topic, const char *payload, uint8_t qos)
{
    if (client == NULL || topic == NULL || payload == NULL) {
        return -1;
    }

    if (client->state != MQTT_STATE_CONNECTED) {
        MQTT_DebugPrint("[MQTT] ERROR: Not connected, cannot publish.\r\n");
        return -2;
    }

    /* Prepare topic and payload structures */
    MQTTString topic_str = MQTTString_initializer;
    topic_str.cstring = (char *)topic;

    uint16_t payload_len = (uint16_t)strlen(payload);

    /* Serialize PUBLISH packet */
    int serialize_len = MQTTSerialize_publish(
        client->tx_buf,
        MQTT_TX_BUFFER_SIZE,
        0,                          /* dup flag */
        qos,                        /* QoS */
        0,                          /* retained */
        client->packet_id++,        /* packet ID */
        topic_str,                  /* topic */
        (unsigned char *)payload,   /* payload */
        (int)payload_len            /* payload length */
    );

    if (serialize_len <= 0) {
        MQTT_DebugPrint("[MQTT] ERROR: Failed to serialize PUBLISH packet.\r\n");
        return -3;
    }

    /* Send the PUBLISH packet */
    int16_t sent = mqtt_transport_send(client, client->tx_buf, (uint16_t)serialize_len);
    if (sent <= 0) {
        MQTT_DebugPrint("[MQTT] ERROR: Failed to send PUBLISH packet.\r\n");
        client->state = MQTT_STATE_ERROR;
        return -4;
    }

    client->last_activity = HAL_GetTick();

    /* For QoS 1, wait for PUBACK and validate packet ID */
    if (qos == 1) {
        int16_t recv_len = mqtt_transport_recv(client, client->rx_buf, MQTT_RX_BUFFER_SIZE, 3000);
        if (recv_len <= 0) {
            MQTT_DebugPrint("[MQTT] WARNING: No PUBACK received for QoS 1.\r\n");
            /* Not fatal - broker may still have received it */
        } else {
            unsigned char puback_type;
            unsigned char puback_dup;
            unsigned short puback_packet_id;
            if (MQTTDeserialize_puback(&puback_type, &puback_dup, &puback_packet_id,
                                        client->rx_buf, (int)recv_len) != 1) {
                MQTT_DebugPrint("[MQTT] WARNING: Invalid PUBACK response.\r\n");
            } else if (puback_packet_id != (client->packet_id - 1)) {
                MQTT_DebugPrint("[MQTT] WARNING: PUBACK packet ID mismatch.\r\n");
            }
        }
    }

    return 0;
}

int8_t MQTT_Disconnect(MQTTClient_t *client)
{
    if (client == NULL) return -1;

    if (client->state == MQTT_STATE_CONNECTED) {
        /* Serialize DISCONNECT packet */
        int serialize_len = MQTTSerialize_disconnect(
            client->tx_buf,
            MQTT_TX_BUFFER_SIZE
        );

        if (serialize_len > 0) {
            mqtt_transport_send(client, client->tx_buf, (uint16_t)serialize_len);
        }
    }

    /* Close TCP connection */
    WiFi_TCP_Close(client->socket);
    client->state = MQTT_STATE_DISCONNECTED;
    MQTT_DebugPrint("[MQTT] Disconnected.\r\n");

    return 0;
}

uint8_t MQTT_IsConnected(const MQTTClient_t *client)
{
    if (client == NULL) return 0;
    return (client->state == MQTT_STATE_CONNECTED) ? 1 : 0;
}

int8_t MQTT_Ping(MQTTClient_t *client)
{
    if (client == NULL || client->state != MQTT_STATE_CONNECTED) {
        return -1;
    }

    /* Serialize PINGREQ packet */
    int serialize_len = MQTTSerialize_pingreq(
        client->tx_buf,
        MQTT_TX_BUFFER_SIZE
    );

    if (serialize_len <= 0) {
        return -2;
    }

    int16_t sent = mqtt_transport_send(client, client->tx_buf, (uint16_t)serialize_len);
    if (sent <= 0) {
        MQTT_DebugPrint("[MQTT] ERROR: Failed to send PINGREQ.\r\n");
        return -3;
    }

    client->last_activity = HAL_GetTick();

    /* Wait for PINGRESP */
    int16_t recv_len = mqtt_transport_recv(client, client->rx_buf, MQTT_RX_BUFFER_SIZE, 3000);
    if (recv_len <= 0) {
        MQTT_DebugPrint("[MQTT] WARNING: No PINGRESP received.\r\n");
        return -4;
    }

    return 0;
}
