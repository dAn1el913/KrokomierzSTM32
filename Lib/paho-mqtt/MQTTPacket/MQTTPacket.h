/**
 * @file MQTTPacket.h
 * @brief Paho Embedded C MQTT Packet Library - Core Header
 *
 * This is part of the Eclipse Paho Embedded C MQTT client library.
 * It provides MQTT packet serialization/deserialization utilities
 * for resource-constrained embedded systems.
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 * http://www.eclipse.org/legal/epl-v10.html
 *
 * @note This is a minimal subset for MQTT 3.1.1 CONNECT and PUBLISH operations.
 */

#ifndef MQTTPACKET_H
#define MQTTPACKET_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(_WIN64)
#include <winsock2.h>
#else
/* Minimal type definitions for embedded use */
#endif

#include <stdint.h>

/* MQTT Control Packet types */
enum msgTypes {
    CONNECT = 1,
    CONNACK,
    PUBLISH,
    PUBACK,
    PUBREC,
    PUBREL,
    PUBCOMP,
    SUBSCRIBE,
    SUBACK,
    UNSUBSCRIBE,
    UNSUBACK,
    PINGREQ,
    PINGRESP,
    DISCONNECT
};

/**
 * @brief MQTT string structure for topic and client ID.
 */
typedef struct {
    char *cstring;          /**< C-style null-terminated string (or NULL) */
    int   lenstring_len;    /**< Length of lenstring data */
    char *lenstring_data;   /**< Length-prefixed string data (or NULL) */
} MQTTString;

/** @brief Initializer for MQTTString */
#define MQTTString_initializer {NULL, 0, NULL}

/**
 * @brief MQTT fixed header structure.
 */
typedef union {
    uint8_t byte;       /**< Whole byte access */
    struct {
        unsigned int retain  : 1;   /**< Retain flag */
        unsigned int qos     : 2;   /**< QoS level */
        unsigned int dup     : 1;   /**< DUP flag */
        unsigned int type    : 4;   /**< Message type */
    } bits;
} MQTTHeader;

/**
 * @brief Encode the remaining length into the MQTT packet buffer.
 *
 * @param buf    Output buffer.
 * @param length Remaining length value to encode.
 * @return Number of bytes written to buf.
 */
int MQTTPacket_encode(unsigned char *buf, int length);

/**
 * @brief Decode the remaining length from MQTT packet data.
 *
 * @param getcharfn Function to read a byte from the input.
 * @param value     Pointer to receive the decoded length.
 * @return Number of bytes consumed, or -1 on error.
 */
int MQTTPacket_decode(int (*getcharfn)(unsigned char *, int), unsigned int *value);

/**
 * @brief Get the length of an MQTTString when serialized.
 *
 * @param mqttstring The MQTTString to measure.
 * @return Serialized length in bytes (including 2-byte length prefix).
 */
int MQTTstrlen(MQTTString mqttstring);

/**
 * @brief Write a character (byte) to the buffer.
 *
 * @param pptr Pointer to buffer pointer (advanced on return).
 * @param c    Character to write.
 */
void MQTTPacket_writeChar(unsigned char **pptr, unsigned char c);

/**
 * @brief Write a 16-bit integer to the buffer (big-endian).
 *
 * @param pptr Pointer to buffer pointer (advanced on return).
 * @param i    Integer to write.
 */
void MQTTPacket_writeInt(unsigned char **pptr, int i);

/**
 * @brief Write an MQTTString to the buffer.
 *
 * @param pptr       Pointer to buffer pointer (advanced on return).
 * @param mqttstring String to write.
 */
void MQTTPacket_writeMQTTString(unsigned char **pptr, MQTTString mqttstring);

/**
 * @brief Read a 16-bit integer from the buffer (big-endian).
 *
 * @param pptr Pointer to buffer pointer (advanced on return).
 * @return Decoded integer value.
 */
int MQTTPacket_readInt(unsigned char **pptr);

/**
 * @brief Read a character (byte) from the buffer.
 *
 * @param pptr Pointer to buffer pointer (advanced on return).
 * @return Decoded character value.
 */
unsigned char MQTTPacket_readChar(unsigned char **pptr);

/**
 * @brief Read an MQTTString from the buffer.
 *
 * @param mqttstring Pointer to MQTTString to populate.
 * @param pptr       Pointer to buffer pointer (advanced on return).
 * @param enddata    Pointer to end of valid data.
 * @return 1 on success, 0 on failure.
 */
int MQTTPacket_readMQTTString(MQTTString *mqttstring, unsigned char **pptr, unsigned char *enddata);

/**
 * @brief Serialize an MQTT PINGREQ packet.
 *
 * @param buf    Output buffer.
 * @param buflen Buffer size.
 * @return Serialized packet length, or -1 on error.
 */
int MQTTSerialize_pingreq(unsigned char *buf, int buflen);

/**
 * @brief Serialize an MQTT DISCONNECT packet.
 *
 * @param buf    Output buffer.
 * @param buflen Buffer size.
 * @return Serialized packet length, or -1 on error.
 */
int MQTTSerialize_disconnect(unsigned char *buf, int buflen);

#ifdef __cplusplus
}
#endif

#endif /* MQTTPACKET_H */
