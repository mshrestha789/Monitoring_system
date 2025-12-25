#ifndef SRC_SNTP_INTERFACE_H__
#define SRC_SNTP_INTERFACE_H__

/**
 * @brief Enable or disable SNTP debug output.
 * Set to 1 to enable debug output, 0 to disable.
 */
#define SNTP_INTERFACE_DEBUG 0

/**
 * @brief SNTP error codes.
 */
typedef enum
{
    SNTP_OK = 0,    /**< SNTP operation successful. */
    SNTP_ERROR = 1, /**< SNTP operation error. */
} sntp_error_t;

/**
 * @brief Get the current time using SNTP.
 * @return SNTP error code indicating the result of the time synchronization process.
 */
sntp_error_t sntp_interface_get_current_time();

#endif /* SRC_SNTP_INTERFACE_H__ */
