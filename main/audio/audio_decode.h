#ifndef _AUDIO_DECODE_H_
#define _AUDIO_DECODE_H_

#include "Com_config.h"
#include "Com_debug.h"
#include "esp_audio_dec.h"
#include "esp_audio_dec_default.h"


void audio_decode_init(void);
void audio_decode_start(RingbufHandle_t in_buf);

#endif // _AUDIO_DECODE_H_
