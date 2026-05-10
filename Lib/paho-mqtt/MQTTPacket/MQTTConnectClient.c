/**
 * @file MQTTConnectClient.c
 * @brief Paho Embedded C MQTT Packet Library - CONNECT/CONNACK client implementation.
 *
 * Implements serialization of MQTT CONNECT packets and deserialization
 * of CONNACK packets for MQTT 3.1.1.
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 */

#include "MQTTConnect.h"
#include "MQTTPacket.h"

#include <string.h>

/**
 * @brief Serialize an MQTT CONNECT packet into the output buffer.
 *
 * Constructs a complete MQTT CONNECT packet per MQTT 3.1.1 specification.
 * Supports client ID, keep-alive, clean session, will messages, and auth.
 *
 * @param buf     Output buffer.
 * @param buflen  Available buffer size.
 * @param options Pointer to connection options structure.
 * @return Total serialized packet length, or -1 on error.
 */
int MQTTSerialize_connect(unsigned char *buf, int buflen, MQTTPacket_connectData *options)
{
    unsigned char *ptr = buf;
    MQTTHeader header = {0};
    int remaining_length;
    int len = 0;

    if (buf == NULL || options == NULL || buflen < 14) {
        return -1;
    }

    /* Calculate remaining length of CONNECT packet:
     * Variable header: 10 bytes (protocol name + level + flags + keepalive)
     * Payload: client ID + will topic + will msg + username + password */
    remaining_length = 10; /* Variable header is always 10 bytes for MQTT 3.1.1 */

    /* Client ID (required) */
    remaining_length += MQTTstrlen(options->clientID);

    /* Will message (optional) */
    if (options->willFlag) {
        remaining_length += MQTTstrlen(options->will.topicName);
        remaining_length += MQTTstrlen(options->will.message);
    }

    /* Username (optional) */
    if (options->username.cstring || options->username.lenstring_data) {
        remaining_length += MQTTstrlen(options->username);
    }

    /* Password (optional) */
    if (options->password.cstring || options->password.lenstring_data) {
        remaining_length += MQTTstrlen(options->password);
    }

    /* Check buffer is large enough: fixed header (1 + remaining_length_bytes) + remaining */
    int remaining_len_bytes = 1;
    if (remaining_length > 127) remaining_len_bytes = 2;
    if (remaining_length > 16383) remaining_len_bytes = 3;
    if (remaining_length > 2097151) remaining_len_bytes = 4;

    if ((1 + remaining_len_bytes + remaining_length) > buflen) {
        return -1;
    }

    /* Fixed header: packet type = CONNECT (1) */
    header.byte = 0;
    header.bits.type = CONNECT;
    MQTTPacket_writeChar(&ptr, header.byte);

    /* Remaining length (variable-length encoded) */
    ptr += MQTTPacket_encode(ptr, remaining_length);

    /* Variable header: Protocol Name "MQTT" */
    MQTTString protocol_name = MQTTString_initializer;
    if (options->MQTTVersion == 4) {
        protocol_name.cstring = "MQTT";
    } else {
        protocol_name.cstring = "MQIsdp";
    }
    MQTTPacket_writeMQTTString(&ptr, protocol_name);

    /* Protocol Level */
    MQTTPacket_writeChar(&ptr, options->MQTTVersion);

    /* Connect Flags */
    unsigned char connect_flags = 0;
    if (options->cleansession) {
        connect_flags |= 0x02;
    }
    if (options->willFlag) {
        connect_flags |= 0x04;
        connect_flags |= (options->will.qos & 0x03) << 3;
        if (options->will.retained) {
            connect_flags |= 0x20;
        }
    }
    if (options->password.cstring || options->password.lenstring_data) {
        connect_flags |= 0x40;
    }
    if (options->username.cstring || options->username.lenstring_data) {
        connect_flags |= 0x80;
    }
    MQTTPacket_writeChar(&ptr, connect_flags);

    /* Keep Alive (16-bit, big-endian) */
    MQTTPacket_writeInt(&ptr, options->keepAliveInterval);

    /* Payload: Client ID */
    MQTTPacket_writeMQTTString(&ptr, options->clientID);

    /* Payload: Will Topic and Will Message (if will flag is set) */
    if (options->willFlag) {
        MQTTPacket_writeMQTTString(&ptr, options->will.topicName);
        MQTTPacket_writeMQTTString(&ptr, options->will.message);
    }

    /* Payload: Username (if present) */
    if (options->username.cstring || options->username.lenstring_data) {
        MQTTPacket_writeMQTTString(&ptr, options->username);
    }

    /* Payload: Password (if present) */
    if (options->password.cstring || options->password.lenstring_data) {
        MQTTPacket_writeMQTTString(&ptr, options->password);
    }

    len = (int)(ptr - buf);
    return len;
}

/**
 * @brief Deserialize an MQTT CONNACK packet.
 *
 * Parses a CONNACK packet to extract the session present flag
 * and the return code.
 *
 * @param sessionPresent Pointer to receive session present flag (0 or 1).
 * @param connack_rc     Pointer to receive CONNACK return code.
 * @param buf            Input buffer containing the CONNACK packet.
 * @param buflen         Length of the input buffer.
 * @return 1 on success, 0 on failure.
 */
int MQTTDeserialize_connack(unsigned char *sessionPresent, unsigned char *connack_rc,
                             unsigned char *buf, int buflen)
{
    MQTTHeader header = {0};
    unsigned char *curdata = buf;
    unsigned char *enddata = NULL;

    if (buf == NULL || sessionPresent == NULL || connack_rc == NULL || buflen < 4) {
        return 0;
    }

    /* Read fixed header */
    header.byte = MQTTPacket_readChar(&curdata);
    if (header.bits.type != CONNACK) {
        return 0;
    }

    /* Skip remaining length byte(s) - for CONNACK it's always 2 */
    curdata++; /* remaining length = 2 */
    enddata = curdata + 2;

    if (enddata > (buf + buflen)) {
        return 0;
    }

    /* Read Connect Acknowledge Flags (byte 1) */
    unsigned char flags = MQTTPacket_readChar(&curdata);
    *sessionPresent = flags & 0x01;

    /* Read Connect Return Code (byte 2) */
    *connack_rc = MQTTPacket_readChar(&curdata);

    return 1;
}
