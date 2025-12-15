#ifndef _COMMU_CALLBACK_H_
#define _COMMU_CALLBACK_H_


#include "Com_config.h"
#include "Com_debug.h"
#include "commu_ws.h"



void commu_ws_register_hello_cb(void (*cb)(void));
void commu_ws_register_audio_cb(void (*cb)(void *, int));

void commu_ws_register_tts_cb(void (*cb)(tts_status_t, char *));
void commu_ws_register_stt_cb(void (*cb)(char *));
void commu_ws_register_llm_cb(void (*cb)(char *, char *));
void commu_ws_register_ws_close_cb(void (*cb)(void));
void commu_ws_register_iot_cb(void (*cb)(char *, char *));


#endif // _COMMU_CALLBACK_H_
