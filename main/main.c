#include <stdio.h>
#include <string.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "esp_sleep.h"
#include "esp_random.h" 
#include "wifi_interface.h"
#include "sntp_interface.h"
#include "mqtts_interface.h"
#include "sensor_manager.h"
#include "sensor_encrypter.h"

#define RETRY_MAX_ATTEMPTS  ( 5U )

// Global declarations
static int g_mqtt_data_len;
static char * g_mqtt_data;
static EventGroupHandle_t g_mqtt_event;

// Function Prototypes
void mqtt_listener(uint32_t mqtt_bit, int mqtt_topic_len, char * mqtt_topic_data, int mqtt_data_len, char * mqtt_data);
void publish_telemetry(char *val); 

void app_main()
{   
    char *telemetry_data = NULL;
    uint32_t output_length;
    uint32_t telemetry_len = 0;
    uint32_t offset;
    static char hex_value[1024]; 
    
    // Initialization
    g_mqtt_event = xEventGroupCreate();
    wifi_interface_init();
    sntp_interface_get_current_time();  
    
    mqtt_interface_init(&mqtt_listener);
    
    xEventGroupWaitBits(g_mqtt_event, MQTT_EVENT_CONNECTED_BIT, pdTRUE, pdFALSE, portMAX_DELAY);
        
    init_sensors();
    
    
    while(1) 
    {
        create_sensor_telemetry("MONT_GH1.0", "Hive", "1.1", &telemetry_data, &telemetry_len);   
		
        
        #if 1
        encrypt_cbc((uint8_t *)telemetry_data, (uint8_t *)telemetry_data, &output_length, (MAX_TELEMETRY_BUFF + 4));
        offset = 0;
        
        // Prevent buffer overflow if output_length is huge
        if (output_length * 2 >= sizeof(hex_value)) {
            printf("Error: Hex buffer too small\n");
            output_length = sizeof(hex_value) / 2 - 1; 
        }

        for (int i = 0; i < output_length; i++) 
        {
            sprintf(hex_value + offset, "%02x", telemetry_data[i]);
            offset += 2;
        }
        hex_value[offset] = '\0';
        #endif
        
        
        publish_telemetry(hex_value);
        
        #if 1
        // 1 hour -> 3.6e9 us
        const uint64_t time_to_sleep = 3.6e9;
        printf("Entering deep sleep for %llu us\n", time_to_sleep);
        
        // Optional: Gracefully disconnect MQTT before sleep to avoid "Keep Alive timeout" on broker
        // mqtt_interface_disconnect(); 

        esp_sleep_enable_timer_wakeup(time_to_sleep);
        esp_deep_sleep_start();
        #endif  
        
        // This part is never reached due to deep sleep reset
        #if 0
        vTaskDelay(2000/portTICK_PERIOD_MS);    
        #endif
    }
}

void publish_telemetry(char *val)
{
    uint8_t publish_success = 0;
    int attempt = 0;
    uint32_t random_retry_time = 0; 

    do
    {
        mqtt_interface_publish("test/message", val);
        
        // Wait for publish confirmation
        EventBits_t bits = xEventGroupWaitBits(g_mqtt_event, MQTT_EVENT_PUBLISHED_BIT, pdTRUE, pdFALSE, 10000 / portTICK_PERIOD_MS);            
        
        if (bits & MQTT_EVENT_PUBLISHED_BIT) 
        {
            printf("\r\nPublish successful");
            publish_success = 1;
        } 
        else 
        {
            // Random delay between 100ms and 1600ms
            uint32_t min_delay_ms = 100;
            uint32_t max_add_ms = 1500;
            
            random_retry_time = min_delay_ms + (esp_random() % max_add_ms);

            printf("\r\nPublish failed. Retrying in %lu ms...", random_retry_time);
        
            vTaskDelay(pdMS_TO_TICKS(random_retry_time));
        }
        attempt++;
    
    } while (!publish_success && attempt < RETRY_MAX_ATTEMPTS);
    
    if (!publish_success && attempt >= RETRY_MAX_ATTEMPTS) 
    {
        printf("\r\nPublish unsuccessful with backoff");
    }
}

void mqtt_listener(uint32_t mqtt_bit, int mqtt_topic_len, char * mqtt_topic_data, int mqtt_data_len, char * mqtt_data)
{
    g_mqtt_data_len = mqtt_data_len;
    g_mqtt_data = mqtt_data;
    xEventGroupSetBits( g_mqtt_event, (EventBits_t )mqtt_bit );
}