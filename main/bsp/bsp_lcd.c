#include "bsp_lcd.h"




static esp_lcd_panel_handle_t panel_handle = NULL;
static esp_lcd_panel_io_handle_t io_handle = NULL;
static lv_display_t *lvgl_disp             = NULL;



static void bsp_lcd_pwm_init(void);
static void bsp_lcd_io_init(void);
static void bsp_lcd_lvgl_init(void);




void bsp_lcd_init(void)
{
    bsp_lcd_pwm_init();

    bsp_lcd_io_init();

    bsp_lcd_lvgl_init();

    bsp_lcd_on();
}

void bsp_lcd_on(void)
{
    // // Turn on backlight
    // ESP_ERROR_CHECK(gpio_set_level(PIN_NUM_BK_LIGHT,
    //                                LCD_BK_LIGHT_ON_LEVEL)
    // );

    ledc_set_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL, LCD_BL_LEDC_DUTY);
    ledc_update_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL); // 必须加这句
}


void bsp_lcd_off(void)
{
    // // Turn off backlight
    // ESP_ERROR_CHECK(gpio_set_level(PIN_NUM_BK_LIGHT,
    //                                LCD_BK_LIGHT_OFF_LEVEL)
    // );
    ledc_set_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL, 0);
    ledc_update_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL); // 必须加这句
}


void bsp_lcd_set_brightness(bright_light_level_t brightness_level)
{
    ledc_set_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL, (1023 / 5 * brightness_level));
    ledc_update_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL); // 必须加这句
}



// ====================== static内部函数 =========================



static void bsp_lcd_pwm_init(void)
{
    // Prepare and then apply the LEDC PWM timer configuration
    ledc_timer_config_t ledc_timer = {
        .speed_mode      = LCD_BL_LEDC_MODE,
        .timer_num       = LCD_BL_LEDC_TIMER,
        .duty_resolution = LEDC_TIMER_10_BIT, // Set duty resolution to 14 bits
        .freq_hz         = LCD_BL_LEDC_FREQ,  // Frequency in Hertz. Set to 5 kHz
        .clk_cfg         = LEDC_AUTO_CLK      // Auto select the clock source
    };
    ledc_timer_config(&ledc_timer);

    // Prepare and then apply the LEDC PWM channel configuration
    ledc_channel_config_t ledc_channel = {
        .gpio_num   = PIN_NUM_BK_LIGHT,
        .speed_mode = LCD_BL_LEDC_MODE,
        .channel    = LCD_BL_LEDC_CHANNEL,
        .intr_type  = LEDC_INTR_DISABLE,
        .timer_sel  = LCD_BL_LEDC_TIMER,
        .duty       = LCD_BL_LEDC_DUTY, // Set output duty cycle, 2^14 = 16384 (100%)
        .hpoint     = 0,
    };
    ledc_channel_config(&ledc_channel);

    // Initialize fade service.
    ledc_fade_func_install(0);

    // Start the PWM with the initial duty cycle
    ledc_set_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL, LCD_BL_LEDC_DUTY);
    ledc_update_duty(LCD_BL_LEDC_MODE, LCD_BL_LEDC_CHANNEL);

    bsp_lcd_set_brightness(BRIGHT_LIGHT_LEVEL_1);
}

static void bsp_lcd_io_init(void)
{
    // gpio_config_t bk_gpio_config = {
    //     .mode         = GPIO_MODE_OUTPUT,
    //     .pin_bit_mask = 1ULL << PIN_NUM_BK_LIGHT

    // };
    // ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

    spi_bus_config_t buscfg = {
        .sclk_io_num     = PIN_NUM_SCLK,
        .mosi_io_num     = PIN_NUM_MOSI,
        .miso_io_num     = PIN_NUM_MISO,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = LCD_H_RES * LCD_DRAW_BUFF_HEIGHT * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num       = PIN_NUM_LCD_DC,
        .cs_gpio_num       = PIN_NUM_LCD_CS,
        .pclk_hz           = LCD_PIXEL_CLOCK_HZ, // SPI_MASTER_FREQ_40M
        .lcd_cmd_bits      = LCD_CMD_BITS,
        .lcd_param_bits    = LCD_PARAM_BITS,
        .spi_mode          = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST,
                                             &io_config,
                                             &io_handle));
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_NUM_LCD_RST,
        .rgb_ele_order  = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle,
                                             &panel_config,
                                             &panel_handle));
    // Turn off backlight
    // ESP_ERROR_CHECK(gpio_set_level(PIN_NUM_BK_LIGHT,
    //                                LCD_BK_LIGHT_OFF_LEVEL)
    // );

    // Reset the display
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));

    // Initialize LCD panel
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

    // Turn on the screen
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    // ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, false));
}

static void bsp_lcd_lvgl_init(void)
{
    /* Initialize LVGL */
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority     = 4,    /* LVGL task priority */
        .task_stack        = 4096, /* LVGL task stack size */
        .task_affinity     = -1,   /* LVGL task pinned to core (-1 is no affinity) */
        .task_max_sleep_ms = 800,  /* Maximum sleep in LVGL task */
        .timer_period_ms   = 5     /* LVGL timer tick period in ms */
    };
    lvgl_port_init(&lvgl_cfg);

    /* Add LCD screen */
    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle     = io_handle,
        .panel_handle  = panel_handle,
        .buffer_size   = LCD_H_RES * LCD_DRAW_BUFF_HEIGHT,
        .double_buffer = LCD_DRAW_BUFF_DOUBLE,
        .hres          = LCD_H_RES,
        .vres          = LCD_V_RES,
        .monochrome    = false,
        .color_format  = LV_COLOR_FORMAT_RGB565,
        .rotation      = {
                          .swap_xy  = false,
                          .mirror_x = true,
                          .mirror_y = true,
                          },
        .flags = {.buff_dma = true, .swap_bytes = true, .buff_spiram = true},
    };
    lvgl_disp = lvgl_port_add_disp(&disp_cfg);
}
