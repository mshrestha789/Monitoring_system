/*
 * mqtt_interface.c
 *
 *  Created on: Feb 13, 2024
 *      Author: Manish Man Shrestha
 */

#include <stdint.h>
#include "mqtts_interface.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_ota_ops.h"
#include <sys/param.h>


#if MQTT_INTERFACE_DEBUG == 1
#define MQTT_LOG(fmt, ...) ESP_LOGI("MQTTS_INTERFACE", fmt, ##__VA_ARGS__)
#else
#define MQTT_LOG(fmt, ...)
#endif



#define CONFIG_BROKER_BIN_SIZE_TO_SEND 20000

static const char *TAG = "MQTTS_INTERFACE";


extern const uint8_t mqtt_eclipseprojects_io_pem_start[]   asm("_binary_isrgrootx1_pem_start");
extern const uint8_t mqtt_eclipseprojects_io_pem_end[]   asm("_binary_isrgrootx1_pem_end");

static void mqtt_app_start(void);
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) ;


void mqtt_interface_publish(char * pub_topic, char * pub_data);
void mqtt_interface_subscrirbe(char * sub_topic);
void mqtt_interface_unsubscrirbe(char * usub_topic);
void mqtt_interface_stop();

typedef void (*void_func_ptr)(uint32_t mqtt_bit, int mqtt_topic_len, char * mqtt_topic_data, int mqtt_data_len, char * mqtt_data);
static void_func_ptr fire_mqtt_info;

static esp_mqtt_client_handle_t g_mqtt_client;


void mqtt_interface_init(void (*mqtt_callback)(uint32_t mqtt_bit, int mqtt_topic_len,
    char * mqtt_topic_data, int mqtt_data_len, char * mqtt_data))
{
    fire_mqtt_info = mqtt_callback;
    mqtt_app_start();
}


static void mqtt_app_start(void)
{
    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker = {
            .address.uri = MQTT_BROKER_URI,			
			.verification.certificate = (const char *)mqtt_eclipseprojects_io_pem_start
						
        },
        .credentials ={               
            .username= MQTT_USERNAME,
			.authentication.password = MQTT_PASSWORD
        }
    };

    MQTT_LOG("[APP] Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
    //esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
	g_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    /* The last argument may be used to pass data to the event handler, in this example mqtt_event_handler */
    esp_mqtt_client_register_event(g_mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(g_mqtt_client);
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    uint32_t mqtt_event_bit = 0, mqtt_topic_len = 0, mqtt_data_len = 0;
    char * mqtt_topic_data, * mqtt_data;
    mqtt_data = 0;
    mqtt_topic_data = 0;

	ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32, base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    //esp_mqtt_client_handle_t client = event->client;
    //int msg_id;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        MQTT_LOG("MQTT_EVENT_CONNECTED");
        mqtt_event_bit = MQTT_EVENT_CONNECTED_BIT;
        break;
    case MQTT_EVENT_DISCONNECTED:
        MQTT_LOG("MQTT_EVENT_DISCONNECTED");
		mqtt_event_bit = MQTT_EVENT_DISCONNECTED_BIT;
        break;

    case MQTT_EVENT_SUBSCRIBED:
        MQTT_LOG("MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        mqtt_event_bit = MQTT_EVENT_SUBSCRIBED_BIT;
        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        MQTT_LOG("MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
		mqtt_event_bit = MQTT_EVENT_UNSUBSCRIBED_BIT;
        break;
    case MQTT_EVENT_PUBLISHED:
        MQTT_LOG("MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
		mqtt_event_bit = MQTT_EVENT_PUBLISHED_BIT;
        break;
    case MQTT_EVENT_DATA:
        MQTT_LOG("MQTT_EVENT_DATA");
        mqtt_event_bit = MQTT_EVENT_DATA_BIT;
        mqtt_topic_data = event->topic;
        mqtt_topic_len = event->topic_len;
        mqtt_data = event->data;
        mqtt_data_len = event->data_len;
        break;
    case MQTT_EVENT_ERROR:
        MQTT_LOG("MQTT_EVENT_ERROR");
        if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            MQTT_LOG("Last error code reported from esp-tls: 0x%x", event->error_handle->esp_tls_last_esp_err);
            MQTT_LOG("Last tls stack error number: 0x%x", event->error_handle->esp_tls_stack_err);
            MQTT_LOG("Last captured errno : %d (%s)",  event->error_handle->esp_transport_sock_errno,
                     strerror(event->error_handle->esp_transport_sock_errno));
        } else if (event->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) {
            MQTT_LOG("Connection refused error: 0x%x", event->error_handle->connect_return_code);
        } else {
            ESP_LOGW(TAG, "Unknown error type: 0x%x", event->error_handle->error_type);
        }
		mqtt_event_bit = MQTT_EVENT_ERROR_BIT;
        break;
    default:
        MQTT_LOG("Other event id:%d", event->event_id);
        break;
    }
	fire_mqtt_info(mqtt_event_bit, mqtt_topic_len, mqtt_topic_data, mqtt_data_len, mqtt_data);
}

void mqtt_interface_publish(char * pub_topic, char * pub_data)
{
    int msg_id;
    msg_id = esp_mqtt_client_publish(g_mqtt_client, pub_topic, pub_data, 0, 1, 0);
    MQTT_LOG("Sent publish successful, msg_id=%d", msg_id);
}


void mqtt_interface_subscrirbe(char * sub_topic)
{
    int msg_id;
    msg_id = esp_mqtt_client_subscribe(g_mqtt_client, sub_topic, 0);;
    MQTT_LOG("Sent subscribe successful, msg_id=%d", msg_id);
}

void mqtt_interface_unsubscrirbe(char * usub_topic)
{
    int msg_id;
    msg_id = esp_mqtt_client_unsubscribe(g_mqtt_client, usub_topic);;
    MQTT_LOG("Sent unsubscribe successful, msg_id=%d", msg_id);
}

void mqtt_interface_stop()
{

    esp_mqtt_client_destroy(g_mqtt_client);
    for(int i = 0; i< 11000; i++);
    esp_mqtt_client_stop(g_mqtt_client);
}

