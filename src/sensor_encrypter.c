#include "sensor_encrypter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aes.h"
#include "pkcs7_padding.h"


#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

static const char *TAG = "ENC";


static uint8_t AES_KEY[16] = {0};
static uint8_t AES_IV[16]  = {0};
static bool keys_loaded = false;

// Function to load keys from NVS
void load_keys_from_nvs(void) {
    esp_err_t err;
    nvs_handle_t my_handle;

    // Open NVS namespace "storage"
    err = nvs_open("storage", NVS_READONLY, &my_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS handle: %s", esp_err_to_name(err));
        return;
    }

    // Read Key
    size_t required_size = sizeof(AES_KEY);
    err = nvs_get_blob(my_handle, "aes_key", AES_KEY, &required_size);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to load AES KEY!");
    }

    // Read IV
    required_size = sizeof(AES_IV);
    err = nvs_get_blob(my_handle, "aes_iv", AES_IV, &required_size);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to load AES IV!");
    }

    // Close
    nvs_close(my_handle);
    keys_loaded = true;
    ESP_LOGI(TAG, "Encryption keys loaded from NVS.");
}

void encrypt_cbc(uint8_t* input, uint8_t* output, uint32_t* output_length, uint32_t max_output_size) {
    
    
    if (!keys_loaded) {
        load_keys_from_nvs();
    }

    // Check if keys are valid (prevent crash if NVS was empty)
    if (!keys_loaded) {
         *output_length = 0;
         ESP_LOGE(TAG, "Cannot encrypt: Keys not loaded.");
         return;
    }

    uint32_t dlen = strlen((char *)input);
    uint32_t dlenu = (dlen + 15) / 16 * 16;

    if (dlenu > 1024 || dlenu > max_output_size) { 
        *output_length = 0;
        return;
    }

    uint8_t hexarray[dlenu];
    memset(hexarray, 0, dlenu);
    memcpy(hexarray, input, dlen);

    pkcs7_padding_pad_buffer(hexarray, dlen, dlenu, 16);

    struct AES_ctx ctx;
    
    AES_init_ctx_iv(&ctx, AES_KEY, AES_IV);

    AES_CBC_encrypt_buffer(&ctx, hexarray, dlenu);

    *output_length = dlenu;
    memcpy(output, hexarray, dlenu);
}