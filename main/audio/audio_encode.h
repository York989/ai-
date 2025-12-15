#ifndef _AUDIO_ENCODE_H_
#define _AUDIO_ENCODE_H_

#include "Com_debug.h"
#include "Com_config.h"

#include "esp_audio_enc_default.h"
#include "esp_audio_enc_reg.h"
#include "esp_audio_enc.h"

void audio_encode_init(void);
void audio_encode_start(RingbufHandle_t in_buffer, RingbufHandle_t out_buffer);

#endif // _AUDIO_ENCODE_H_
