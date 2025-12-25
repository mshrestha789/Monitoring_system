/*
 * mqtt_interface.h
 *
 *  Created on: Feb 13, 2024
 *      Author: Manish Man Shrestha
 */

#ifndef __MQTT_INTERFACE_H__
#define __MQTT_INTERFACE_H__


#define MQTT_INTERFACE_DEBUG 0

#define MQTT_BROKER_URI				"mqtts://mqtt_uri:port"
#define MQTT_USERNAME				"MQTT_user"
#define MQTT_PASSWORD				"MQTT_pass"



#define MQTT_EVENT_CONNECTED_BIT 			BIT0
#define MQTT_EVENT_DISCONNECTED_BIT 		BIT1
#define MQTT_EVENT_SUBSCRIBED_BIT			BIT2
#define MQTT_EVENT_UNSUBSCRIBED_BIT			BIT3
#define MQTT_EVENT_PUBLISHED_BIT			BIT4
#define MQTT_EVENT_DATA_BIT					BIT5
#define MQTT_EVENT_ERROR_BIT				BIT6
#define MQTT_ERROR_BIT 						BIT7


void mqtt_interface_init(void (*mqtt_callback)(uint32_t mqtt_bit, int mqtt_topic_len, char * mqtt_topic_data, int mqtt_data_len, char * mqtt_data));
void mqtt_interface_publish(char * pub_topic, char * pub_data);
void mqtt_interface_subscrirbe(char * sub_topic);
void mqtt_interface_unsubscrirbe(char * usub_topic);
void mqtt_interface_stop();

#endif
