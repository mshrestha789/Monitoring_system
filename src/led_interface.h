/*
 * led_interface.h
 *
 *  Created on: Nov 20, 2022
 *      Author: Manish
 */

#ifndef SRC_LED_INTERFACE_H_
#define SRC_LED_INTERFACE_H_


#include "inttypes.h"

void led_blink_init(uint32_t led_gpio_no, uint32_t led_on_time_ms, uint32_t led_off_time_ms);



#endif /* SRC_LED_INTERFACE_H_ */
