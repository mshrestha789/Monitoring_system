/**
 * @file sntp_interface.c
 * @brief SNTP Interface Implementation
 */

#include "sntp_interface.h"
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include <time.h>
#include "esp_sntp.h"

//#include "lwip/apps/sntp.h"

#if SNTP_INTERFACE_DEBUG == 1
#define SNTP_LOG(fmt, ...) ESP_LOGI("sntp_interface", fmt, ##__VA_ARGS__)
#else
#define SNTP_LOG(fmt, ...)
#endif

#define SNTP_SERVER_1 "pool.ntp.org"
#define SNTP_SERVER_2 "time.google.com"
#define SNTP_SERVER_3 "ntp.ubuntu.com"

/**
 * @brief Get the current time using SNTP.
 * @return SNTP error code indicating the result of the time synchronization process.
 */
sntp_error_t sntp_interface_get_current_time();

/**
 * @brief Check if the obtained time is valid.
 * @return SNTP error code indicating the result of the time check.
 */
static sntp_error_t check_time(void);

/**
 * @brief Initialize SNTP with multiple servers.
 */
static void initialize_sntp(void);

/**
 * @brief Obtain time from SNTP servers.
 */
static void obtain_sntp_time(void);

/**
 * @brief Set the time zone.
 */
static void set_time_zone(void);

sntp_error_t sntp_interface_get_current_time()
{
    sntp_error_t e = SNTP_ERROR;

    initialize_sntp();
    obtain_sntp_time();
    esp_sntp_stop();

    e = check_time();
    if (e == SNTP_ERROR)
    {
        SNTP_LOG("Time not set");
    }
    set_time_zone();
    return e;
}

static sntp_error_t check_time(void)
{
    sntp_error_t ret_val = SNTP_OK;
    time_t now;
    struct tm timeinfo;

    time(&now);
    localtime_r(&now, &timeinfo);

    // Is time set? If not, tm_year will be (1970 - 1900).
    if (timeinfo.tm_year < (2020 - 1900))
    {
        ret_val = SNTP_ERROR;
    }
    return ret_val;
}

static void initialize_sntp(void)
{
    SNTP_LOG("Initializing SNTP");

    // Configure multiple SNTP servers
    const char* sntp_servers[] = {SNTP_SERVER_1, SNTP_SERVER_2, SNTP_SERVER_3};
    const int num_servers = sizeof(sntp_servers) / sizeof(sntp_servers[0]);

    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_set_sync_mode(SNTP_SYNC_MODE_IMMED);

    for (int i = 0; i < num_servers; i++)
    {
        esp_sntp_setservername(i, sntp_servers[i]);
    }

    esp_sntp_init();
}

static void obtain_sntp_time(void)
{
    time_t now = 0;
    struct tm timeinfo = {0};
    int retry = 0;
    const int retry_count = 10;

    while (timeinfo.tm_year < (2016 - 1900) && ++retry < retry_count)
    {
        SNTP_LOG("SNTP obtain time");
        vTaskDelay(2000 / portTICK_PERIOD_MS);
        time(&now);
        localtime_r(&now, &timeinfo);
    }
}

static void set_time_zone(void)
{
    setenv("TZ", "CST6CDT,M3.2.0/2,M11.1.0/2", 1);
    tzset();
}
