#ifndef _BSP_SOUND_H_
#define _BSP_SOUND_H_

#include "driver/i2c_master.h"

#include "driver/i2s_std.h"
#include "driver/i2s_tdm.h"
#include "soc/soc_caps.h"

#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_private/rtc_clk.h"

#include "esp_log.h"
#include "unity.h"


void bsp_sound_init(float sound, float gain);
esp_err_t bsp_sound_read(void *data, int size);
esp_err_t bsp_sound_write(void *data, int size);
void bsp_sound_set_mute(bool mute);
void bsp_sound_set_valume(int volume);

#endif // _BSP_SOUND_H_
