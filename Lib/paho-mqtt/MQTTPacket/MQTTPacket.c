/**
 * @file MQTTPacket.c
 * @brief Paho Embedded C MQTT Packet Library - Core implementation.
 *
 * Provides utility functions for MQTT packet encoding/decoding,
 * string handling, and common packet types (PINGREQ, DISCONNECT).
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 */

#include "MQTTPacket.h"

#include <string.h>

/**
 * @brief Encode the MQTT remaining length field.
 *
 * Uses the variable-length encoding scheme defined in MQTT 3.1.1 spec.
 *
 * @param buf    Output buffer (minimum 4 bytes).
 * @param length Value to encode.
 * @return Number of bytes written.
 */
int MQTTPacket_encode(unsigned char *buf, int length)
{
    int rc = 0;
    int d;

    do {
        d = length % 128;
        length /= 128;
        /* If there are more digits to encode, set the top bit */
        if (length > 0) {
            d |= 0x80;
        }
        buf[rc++] = (unsigned char)d;
    } while (length > 0);

    return rc;
}

/**
 * @brief Decode the MQTT remaining length field.
 *
 * @param getcharfn Function pointer to read one byte from input.
 * @param value     Pointer to receive decoded length.
 * @return Number of bytes consumed, or -1 on error.
 */
int MQTTPacket_decode(int (*getcharfn)(unsigned char *, int), unsigned int *value)
{
    unsigned char c;
    int multiplier = 1;
    int len = 0;

    *value = 0;

    do {
        if (++len > 4) {
            return -1; /* Malformed remaining length */
        }
        if ((*getcharfn)(&c, 1) != 1) {
            return -1;
        }
        *value += (unsigned int)(c & 0x7F) * multiplier;
        multiplier *= 128;
    } while ((c & 0x80) != 0);

    return len;
}

/**
 * @brief Calculate serialized length of an MQTTString.
 *
 * @param mqttstring String to measure.
 * @return Total bytes needed (2-byte length prefix + string data).
 */
int MQTTstrlen(MQTTString mqttstring)
{
    int rc = 0;

    if (mqttstring.cstring) {
        rc = (int)strlen(mqttstring.cstring);
    } else if (mqttstring.lenstring_data) {
        rc = mqttstring.lenstring_len;
    }

    return rc + 2; /* +2 for the length prefix */
}

/**
 * @brief Write a single byte to the buffer and advance pointer.
 */
void MQTTPacket_writeChar(unsigned char **pptr, unsigned char c)
{
    **pptr = c;
    (*pptr)++;
}

/**
 * @brief Write a 16-bit integer in big-endian format and advance pointer.
 */
void MQTTPacket_writeInt(unsigned char **pptr, int i)
{
    **pptr = (unsigned char)(i / 256);
    (*pptr)++;
    **pptr = (unsigned char)(i % 256);
    (*pptr)++;
}

/**
 * @brief Write an MQTTString to the buffer and advance pointer.
 *
 * Writes a 2-byte length prefix followed by the string data.
 */
void MQTTPacket_writeMQTTString(unsigned char **pptr, MQTTString mqttstring)
{
    if (mqttstring.cstring) {
        int len = (int)strlen(mqttstring.cstring);
        MQTTPacket_writeInt(pptr, len);
        memcpy(*pptr, mqttstring.cstring, len);
        *pptr += len;
    } else if (mqttstring.lenstring_data && mqttstring.lenstring_len > 0) {
        MQTTPacket_writeInt(pptr, mqttstring.lenstring_len);
        memcpy(*pptr, mqttstring.lenstring_data, mqttstring.lenstring_len);
        *pptr += mqttstring.lenstring_len;
    } else {
        MQTTPacket_writeInt(pptr, 0);
    }
}

/**
 * @brief Read a 16-bit integer from the buffer (big-endian) and advance pointer.
 */
int MQTTPacket_readInt(unsigned char **pptr)
{
    int value;
    value = 256 * (**pptr);
    (*pptr)++;
    value += (**pptr);
    (*pptr)++;
    return value;
}

/**
 * @brief Read a single byte from the buffer and advance pointer.
 */
unsigned char MQTTPacket_readChar(unsigned char **pptr)
{
    unsigned char c = **pptr;
    (*pptr)++;
    return c;
}

/**
 * @brief Read an MQTTString from the buffer.
 *
 * Reads a 2-byte length prefix followed by string data.
 *
 * @param mqttstring Pointer to MQTTString to populate.
 * @param pptr       Pointer to buffer pointer.
 * @param enddata    Pointer to end of valid data.
 * @return 1 on success, 0 if insufficient data.
 */
int MQTTPacket_readMQTTString(MQTTString *mqttstring, unsigned char **pptr, unsigned char *enddata)
{
    int len;

    /* Need at least 2 bytes for the length */
    if (enddata - *pptr < 2) {
        return 0;
    }

    len = MQTTPacket_readInt(pptr);

    if (&(*pptr)[len] > enddata) {
        return 0;
    }

    mqttstring->lenstring_len  = len;
    mqttstring->lenstring_data = (char *)*pptr;
    mqttstring->cstring = NULL;
    *pptr += len;

    return 1;
}

/**
 * @brief Serialize an MQTT PINGREQ packet.
 *
 * PINGREQ is a fixed 2-byte packet: [0xC0, 0x00]
 */
int MQTTSerialize_pingreq(unsigned char *buf, int buflen)
{
    if (buflen < 2) {
        return -1;
    }

    buf[0] = (unsigned char)((PINGREQ << 4) & 0xF0);
    buf[1] = 0;

    return 2;
}

/**
 * @brief Serialize an MQTT DISCONNECT packet.
 *
 * DISCONNECT is a fixed 2-byte packet: [0xE0, 0x00]
 */
int MQTTSerialize_disconnect(unsigned char *buf, int buflen)
{
    if (buflen < 2) {
        return -1;
    }

    buf[0] = (unsigned char)((DISCONNECT << 4) & 0xF0);
    buf[1] = 0;

    return 2;
}
