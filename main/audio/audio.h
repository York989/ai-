#ifndef _AUDIO_H_
#define _AUDIO_H_

#include "Com_config.h"
#include "Com_debug.h"
#include "esp_afe_sr_iface.h"
#include "esp_afe_sr_models.h"
#include "esp_heap_caps.h"
#include "bsp_sound.h"


void audio_sr_init(void);
void audio_sr_start(RingbufHandle_t buf, void(*wake_up_cb)(void), void(*vad_change_cb)(vad_state_t));


#endif // _AUDIO_H_

