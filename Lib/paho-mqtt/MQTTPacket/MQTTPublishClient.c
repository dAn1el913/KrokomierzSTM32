/**
 * @file MQTTPublishClient.c
 * @brief Paho Embedded C MQTT Packet Library - PUBLISH client implementation.
 *
 * Implements serialization of MQTT PUBLISH packets for MQTT 3.1.1.
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 */

#include "MQTTPacket.h"

#include <string.h>

/**
 * @brief Serialize an MQTT PUBLISH packet into the output buffer.
 *
 * Constructs a complete MQTT PUBLISH packet per MQTT 3.1.1 specification.
 *
 * @param buf        Output buffer.
 * @param buflen     Available buffer size.
 * @param dup        DUP flag (0 or 1).
 * @param qos        QoS level (0, 1, or 2).
 * @param retained   Retain flag (0 or 1).
 * @param packetid   Packet identifier (used for QoS > 0).
 * @param topicName  Topic name as MQTTString.
 * @param payload    Payload data.
 * @param payloadlen Payload data length.
 * @return Total serialized packet length, or -1 on error.
 */
int MQTTSerialize_publish(unsigned char *buf, int buflen,
                           unsigned char dup, unsigned char qos, unsigned char retained,
                           unsigned short packetid, MQTTString topicName,
                           unsigned char *payload, int payloadlen)
{
    unsigned char *ptr = buf;
    MQTTHeader header = {0};
    int remaining_length;

    if (buf == NULL || buflen < 5) {
        return -1;
    }

    /* Calculate remaining length:
     * Variable header: topic length (2 + strlen) + packet ID (2, only if QoS > 0)
     * Payload: payloadlen bytes */
    remaining_length = MQTTstrlen(topicName) + payloadlen;
    if (qos > 0) {
        remaining_length += 2; /* Packet identifier */
    }

    /* Check buffer is large enough */
    int remaining_len_bytes = 1;
    if (remaining_length > 127) remaining_len_bytes = 2;
    if (remaining_length > 16383) remaining_len_bytes = 3;
    if (remaining_length > 2097151) remaining_len_bytes = 4;

    if ((1 + remaining_len_bytes + remaining_length) > buflen) {
        return -1;
    }

    /* Fixed header */
    header.byte = 0;
    header.bits.type = PUBLISH;
    header.bits.dup = dup;
    header.bits.qos = qos;
    header.bits.retain = retained;
    MQTTPacket_writeChar(&ptr, header.byte);

    /* Remaining length */
    ptr += MQTTPacket_encode(ptr, remaining_length);

    /* Variable header: Topic Name */
    MQTTPacket_writeMQTTString(&ptr, topicName);

    /* Variable header: Packet Identifier (only for QoS 1 and 2) */
    if (qos > 0) {
        MQTTPacket_writeInt(&ptr, (int)packetid);
    }

    /* Payload */
    if (payload != NULL && payloadlen > 0) {
        memcpy(ptr, payload, payloadlen);
        ptr += payloadlen;
    }

    return (int)(ptr - buf);
}

/**
 * @brief Deserialize an MQTT PUBACK packet.
 *
 * Parses a PUBACK packet to extract the packet identifier.
 * Used for QoS 1 publish acknowledgement.
 *
 * @param packettype Pointer to receive packet type (should be PUBACK=4).
 * @param dup        Pointer to receive DUP flag.
 * @param packetid   Pointer to receive packet identifier.
 * @param buf        Input buffer containing the PUBACK packet.
 * @param buflen     Length of the input buffer.
 * @return 1 on success, 0 on failure.
 */
int MQTTDeserialize_puback(unsigned char *packettype, unsigned char *dup,
                            unsigned short *packetid,
                            unsigned char *buf, int buflen)
{
    MQTTHeader header = {0};
    unsigned char *curdata = buf;

    if (buf == NULL || packettype == NULL || dup == NULL ||
        packetid == NULL || buflen < 4) {
        return 0;
    }

    /* Read fixed header */
    header.byte = MQTTPacket_readChar(&curdata);
    *packettype = header.bits.type;
    *dup = header.bits.dup;

    if (header.bits.type != PUBACK) {
        return 0;
    }

    /* Skip remaining length (should be 2) */
    curdata++;

    /* Read Packet Identifier */
    *packetid = (unsigned short)MQTTPacket_readInt(&curdata);

    return 1;
}
