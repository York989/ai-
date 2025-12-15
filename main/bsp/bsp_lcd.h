#ifndef _BSP_LCD_H_
#define _BSP_LCD_H_


#include "Com_config.h"
#include "Com_debug.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"

#include "driver/ledc.h"
#include "esp_lvgl_port.h"
#include "soc/ledc_periph.h"

/* lcd */
#define LCD_PIXEL_CLOCK_HZ     (40 * 1000 * 1000)
#define LCD_BK_LIGHT_ON_LEVEL  1
#define LCD_BK_LIGHT_OFF_LEVEL !LCD_BK_LIGHT_ON_LEVEL
#define LCD_DRAW_BUFF_HEIGHT   40


#define PIN_NUM_LCD_RST        16
#define PIN_NUM_SCLK           47
#define PIN_NUM_MOSI           48
#define PIN_NUM_MISO           18
#define PIN_NUM_LCD_DC         45
#define PIN_NUM_LCD_CS         21
#define PIN_NUM_BK_LIGHT       40

#define LCD_CMD_BITS           8
#define LCD_PARAM_BITS         8
#define LCD_H_RES              (240)
#define LCD_V_RES              (320)
#define LCD_HOST               SPI2_HOST


/* pwm */
#define LCD_BL_LEDC_CHANNEL    LEDC_CHANNEL_0
#define LCD_BL_LEDC_TIMER      LEDC_TIMER_0
#define LCD_BL_LEDC_MODE       LEDC_LOW_SPEED_MODE
#define LCD_BL_LEDC_DUTY       (1023 / 2) // 占空比设定为 40%
#define LCD_BL_LEDC_FREQ       (5000)     // 频率设定为 5kHz


/* lvgl */
#define LCD_DRAW_BUFF_DOUBLE   0


void bsp_lcd_init(void);
void bsp_lcd_on(void);
void bsp_lcd_off(void);
void bsp_lcd_set_brightness(bright_light_level_t brightness_level);


LV_FONT_DECLARE(font_puhui_16_4); // 声明字体




#endif // _BSP_LCD_H_
