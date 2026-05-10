/**
 * @file MQTTFormat.h
 * @brief Paho Embedded C MQTT Packet Library - Packet formatting utilities.
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 */

#ifndef MQTTFORMAT_H
#define MQTTFORMAT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "MQTTPacket.h"
#include "MQTTConnect.h"

/**
 * @brief Get a printable string for an MQTT packet type.
 *
 * @param ptype Packet type (from enum msgTypes).
 * @return Pointer to a string describing the packet type.
 */
const char *MQTTFormat_toClientString(unsigned char ptype);

/**
 * @brief Get a printable string for a CONNACK return code.
 *
 * @param rc CONNACK return code value.
 * @return Pointer to a string describing the return code.
 */
const char *MQTTFormat_toServerString(unsigned char rc);

#ifdef __cplusplus
}
#endif

#endif /* MQTTFORMAT_H */
