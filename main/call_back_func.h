#ifndef _CALL_BACK_FUNC_H_
#define _CALL_BACK_FUNC_H_


#include "Com_config.h"
#include "Com_debug.h"
#include "audio.h"
#include "audio_decode.h"
#include "audio_encode.h"

#include "bsp_sound.h"
#include "bsp_wifi.h"
#include "bsp_ws2812.h"
#include "commu_callback.h"
#include "commu_ws.h"
#include "display/display.h"
#include "ota.h"
#include <stdio.h>

void wifi_succ_cb(void);
void wake_up_cb(void);
void vad_change_cb(vad_state_t vad_state);
void creat_ring_buffer(void);
void task_test(void *arg);
void hello_cb(void);
void audio_cb(void *data, int len);
void ws_close_cb(void);

void tts_cb(tts_status_t, char *);
void stt_cb(char *);
void llm_cb(char *, char *);
void iot_cb(char *, char *);



#endif // _CALL_BACK_FUNC_H_
