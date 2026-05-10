/**
 * @file MQTTFormat.c
 * @brief Paho Embedded C MQTT Packet Library - Formatting utilities.
 *
 * Provides human-readable string representations of MQTT packet types
 * and CONNACK return codes for debugging purposes.
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 */

#include "MQTTFormat.h"

/**
 * @brief String table for MQTT packet types.
 */
static const char *packet_names[] = {
    "RESERVED",     /* 0 */
    "CONNECT",      /* 1 */
    "CONNACK",      /* 2 */
    "PUBLISH",      /* 3 */
    "PUBACK",       /* 4 */
    "PUBREC",       /* 5 */
    "PUBREL",       /* 6 */
    "PUBCOMP",      /* 7 */
    "SUBSCRIBE",    /* 8 */
    "SUBACK",       /* 9 */
    "UNSUBSCRIBE",  /* 10 */
    "UNSUBACK",     /* 11 */
    "PINGREQ",      /* 12 */
    "PINGRESP",     /* 13 */
    "DISCONNECT"    /* 14 */
};

/**
 * @brief String table for CONNACK return codes.
 */
static const char *connack_strings[] = {
    "Connection Accepted",
    "Connection Refused: unacceptable protocol version",
    "Connection Refused: identifier rejected",
    "Connection Refused: server unavailable",
    "Connection Refused: bad user name or password",
    "Connection Refused: not authorized"
};

const char *MQTTFormat_toClientString(unsigned char ptype)
{
    if (ptype > 14) {
        return "UNKNOWN";
    }
    return packet_names[ptype];
}

const char *MQTTFormat_toServerString(unsigned char rc)
{
    if (rc > 5) {
        return "Unknown return code";
    }
    return connack_strings[rc];
}
