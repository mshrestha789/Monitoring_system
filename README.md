# Multi-Sensor Data Acquisition, Encryption, and IoT Communication System

## Project Overview

This project captures environmental data using an ESP32 microcontroller and a variety of sensors. It includes temperature and humidity from six DHT22 sensors, soil moisture levels from six ADC-based moisture sensors, and soil temperature from five DS18B20 sensors using the OneWire protocol. Data are visualized through UART at 115200 baud rate, encrypted using AES for security, and transmitted to the HiveMQ cloud via MQTTS, enabling real-time monitoring suitable for agriculture, environmental monitoring, and smart home applications.

## Hardware Setup

### Components Required

- ESP32-S3 Microcontroller
- 6 x DHT22 Temperature and Humidity Sensors
- 6 x Soil Moisture Sensors (Analog Output)
- 6 x DS18B20 Temperature Sensors
- 1 x 4.7kΩ Resistors (for DS18B20 sensors)
- Power Supply (3.3V and 5V)

### Connection Diagram

| Sensor Type   | Sensor Number | GPIO Pin | Power Supply |
|---------------|---------------|----------|--------------|
| DHT22         | 1-6           | 4, 5, 6, 7, 15, 16 | 3.3V       |
| Moisture ADC  | 1-6           | 9, 10, 11, 12, 13, 14 (ADC1_8-9, ADC2_0-3) | 5V |
| DS18B20       | 1-6           | 19       | 3.3V         |

**Note:** All DS18B20 sensors are connected to GPIO 19 using the OneWire protocol. Ensure a 4.7kΩ pull-up resistor is connected between the data line and power supply for reliable communication.

## MQTT Communication and Cloud Setup

The encrypted sensor data is transmitted to the HiveMQ cloud using MQTTS for secure IoT communication. To ensure reliable data delivery, the system implements a random backoff mechanism. If an MQTT publish fails, the device waits for a random interval (between 100ms and 1600ms) before retrying. It will attempt to publish up to 5 times before giving up and entering deep sleep. To set up your HiveMQ Cloud:

1. **Create a Free Cluster**: Sign up and create a free cluster on the [HiveMQ Cloud dashboard](https://console.hivemq.cloud/). Once created, you'll receive a cluster connection string and port (8883), visible in the overview page of your cluster dashboard.
   
2. **MQTT Client Configuration**: The MQTT cluster information (username, broker URI, password) is specified in the `mqtt_interface.h` file within the firmware. This information is crucial for connecting your device to the HiveMQ Cloud.

3. **Certificate for Secure Communication**: A certificate (CA) is required for secure MQTTS communication. A default certificate can be found in the [HiveMQ Community FAQs](https://community.hivemq.com/t/frequently-asked-questions/514). This certificate is stored in the `isrgrootx1.pem` file and processed within `mqtt_interface.c`. 
   - **Custom Certificate**: For those interested in generating their own certificate, follow the instructions provided in the [HiveMQ Documentation](https://docs.hivemq.com/hivemq/4.9/user-guide/howtos.html). Custom certificates provide an additional layer of security for your MQTT communication.

## Software Installation

1. **Prepare the ESP-IDF Environment**: Follow the [official ESP-IDF setup guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/index.html) to install and configure ESP-IDF.
2. **Build and Flash the Project**:
   - Navigate to the project directory.
   - Run `idf.py -p COM3 flash monitor` to build, flash, and monitor the project.
   - Replace `COM3` with the appropriate COM port for your ESP32 device.

## Data Encryption

The system integrates AES encryption in CBC mode with PKCS#7 padding to secure the telemetry data. The encryption function, AES key, and IV are defined in `sensor_encrypter.c`.
## Data Encryption

The system integrates AES encryption in CBC mode with PKCS#7 padding to secure the telemetry data. 
**Security Note:** Instead of hardcoding keys in the source code, this system is designed to load the AES Key and IV from the ESP32's Non-Volatile Storage (NVS). This ensures that credentials are not exposed in the codebase.

## Key Provisioning (One-Time Setup)

Before deploying the device, you must write your AES Key and IV to the NVS partition. This only needs to be done once.

1.  **Add the provisioning function**: Copy the following function into `main.c` (and include `"nvs_flash.h"` and `"nvs.h"`).
2.  **Call it**: Call `write_keys_once();` inside `app_main()`.
3.  **Flash & Run**: Flash the device and monitor the output for "Keys written to NVS successfully!".
4.  **Cleanup**: Remove the function and the call from `main.c` before final deployment.

```c
#include "nvs_flash.h"
#include "nvs.h"

void write_keys_once() {
    nvs_handle_t my_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &my_handle));

    // REPLACE THE STRINGS BELOW WITH YOUR ACTUAL 16-BYTE KEYS
    uint8_t key[16] = "1234567890123456"; 
    uint8_t iv[16]  = "1234567890123456"; 

    ESP_ERROR_CHECK(nvs_set_blob(my_handle, "aes_key", key, 16));
    ESP_ERROR_CHECK(nvs_set_blob(my_handle, "aes_iv", iv, 16));
    
    ESP_ERROR_CHECK(nvs_commit(my_handle));
    nvs_close(my_handle);
    printf("Keys written to NVS successfully!\n");
}
```

## Data Visualization

Sensor data visualization can be achieved through any serial monitor set at 115200 baud rate, or by using the ESP-IDF monitor tool. Encrypted data is outputted in hexadecimal format.

### Visualization Using MQTT Client

For real-time data monitoring through MQTT, you can use various MQTT clients, including the web client provided by HiveMQ. Here's how to set it up:

1. **Access HiveMQ Web Client**: Visit the [HiveMQ Web Client](https://console.hivemq.cloud/clusters/free/1fa69bebe4ed48fbb009079ebf32e91a/web-client) to subscribe to your topic and view the messages. This web client is a convenient tool for quick visualization and testing of your MQTT messages.
   
2. **Subscription to Topic**: In the MQTT client, subscribe to the "test/message" topic (or your custom topic) to start receiving the published sensor data. Ensure your ESP32 device is correctly configured and connected to the internet to publish data to this topic.

3. **Secure Connection**: If you're using a custom certificate for MQTTS, ensure the MQTT client is configured to trust your certificate. This might require importing your CA certificate into the client or browser when using a web client.

## Configuration in Firmware

1. Wi-Fi connectivity configured in `wifi_interface.h`
2. SNTP for time synchronization configured in `sntp_interface.c`.
3. The `CMakeLists.txt` file in the project folder includes `target_add_binary_data(mqtt_test.elf "main/isrgrootx1.pem" TEXT)` to properly handle the certificate.
4. The MQTT cluster information (username, broker URI, password) is specified in the `mqtt_interface.h` file within the firmware.
5. Define sensor nubmers and telemetry buffer size in `sensor_manager.h`.

## Troubleshooting

- Ensure all sensor connections are secure and correctly connected to their respective GPIO pins.
- Verify the power supply voltage matches the requirements for each sensor type.
- Check the 4.7kΩ pull-up resistor on the DS18B20 data line if sensors are unresponsive.
- For connectivity issues, ensure Wi-Fi and MQTT configurations are correctly set in `wifi_interface.h` and `mqtt_interface.h`.

## To enable logging for troubleshooting
- idf.py menuconfig
- go to `Component config`
- go to `Log output`
- go to `Default log verbosity()`
- select `info`
