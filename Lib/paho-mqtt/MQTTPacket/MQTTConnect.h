/**
 * @file MQTTConnect.h
 * @brief Paho Embedded C MQTT Packet Library - CONNECT/CONNACK definitions.
 *
 * @copyright Copyright (c) 2014, 2023 IBM Corp. and others
 * Licensed under the Eclipse Public License 1.0
 */

#ifndef MQTTCONNECT_H
#define MQTTCONNECT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "MQTTPacket.h"

/* CONNACK return codes */
enum connack_return_codes {
    MQTT_CONNECTION_ACCEPTED = 0,
    MQTT_UNNACCEPTABLE_PROTOCOL = 1,
    MQTT_CLIENTID_REJECTED = 2,
    MQTT_SERVER_UNAVAILABLE = 3,
    MQTT_BAD_USERNAME_OR_PASSWORD = 4,
    MQTT_NOT_AUTHORIZED = 5
};

/**
 * @brief MQTT CONNECT packet options.
 */
typedef struct {
    /** The eyecatcher for this structure. Must be MQTC. */
    char struct_id[4];
    /** The version of this structure. Must be 0 */
    int struct_version;
    /** Version of MQTT to be used. 3 = 3.1, 4 = 3.1.1 */
    unsigned char MQTTVersion;
    /** Client identifier */
    MQTTString clientID;
    /** Keep alive interval in seconds */
    unsigned short keepAliveInterval;
    /** Clean session flag */
    unsigned char cleansession;
    /** Will message flag */
    unsigned char willFlag;
    /** Will message options */
    struct {
        MQTTString topicName;
        MQTTString message;
        unsigned char retained;
        unsigned char qos;
    } will;
    /** Username for authentication */
    MQTTString username;
    /** Password for authentication */
    MQTTString password;
} MQTTPacket_connectData;

/** @brief Default initializer for MQTTPacket_connectData */
#define MQTTPacket_connectData_initializer { \
    {'M', 'Q', 'T', 'C'}, \
    0, \
    4, \
    {NULL, 0, NULL}, \
    60, \
    1, \
    0, \
    {MQTTString_initializer, MQTTString_initializer, 0, 0}, \
    MQTTString_initializer, \
    MQTTString_initializer \
}

/**
 * @brief Serialize an MQTT CONNECT packet.
 *
 * @param buf     Output buffer.
 * @param buflen  Buffer size.
 * @param options Connection options.
 * @return Serialized packet length, or -1 on error.
 */
int MQTTSerialize_connect(unsigned char *buf, int buflen, MQTTPacket_connectData *options);

/**
 * @brief Deserialize an MQTT CONNACK packet.
 *
 * @param sessionPresent Pointer to receive session present flag.
 * @param connack_rc     Pointer to receive CONNACK return code.
 * @param buf            Input buffer containing CONNACK packet.
 * @param buflen         Length of input buffer.
 * @return 1 on success, 0 on failure.
 */
int MQTTDeserialize_connack(unsigned char *sessionPresent, unsigned char *connack_rc,
                             unsigned char *buf, int buflen);

#ifdef __cplusplus
}
#endif

#endif /* MQTTCONNECT_H */
