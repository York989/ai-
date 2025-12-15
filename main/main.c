#include "call_back_func.h"



void app_main(void)
{
    bsp_ws2812_init();
    bsp_sound_init(60, 10);
    bsp_wifi_init();

    display_init();

    // for (size_t i = 0; i < 5; i++)
    // {
    //     LOGW("亮度等级: %d", i);
    //     bsp_lcd_set_brightness(BRIGHT_LIGHT_LEVEL_1 + i);
    //     vTaskDelay(3000 / portTICK_PERIOD_MS);
    // }



    display_create_labels(LLM_LABLE);
    display_create_labels(FIXED_LABEL);
    bsp_wifi_start(wifi_succ_cb);
    // while (1)
    // {
    //     vTaskDelay(100 / portTICK_PERIOD_MS);
    // }
}

void task_test(void *arg)
{
    size_t size = 0;
    while (1)
    {
        void *data = xRingbufferReceive(g_ring_buf.encode_ws_buf, &size, portMAX_DELAY);
        if (data && size > 0)
        {
            xRingbufferSend(g_ring_buf.ws_decode_buf, data, size, portMAX_DELAY);
            vRingbufferReturnItem(g_ring_buf.encode_ws_buf, data);
        }
    }
}
