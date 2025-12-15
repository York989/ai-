#ifndef _BSP_WS2812_H_
#define _BSP_WS2812_H_

#include "Com_debug.h"
#include "Com_config.h"
#include "led_strip.h"


void bsp_ws2812_init(void);
void bsp_led_on(int r, int g, int b);
void bsp_led_off(void);

#endif // _BSP_WS2812_H_
