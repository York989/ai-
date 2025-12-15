#include "commu_callback.h"





void commu_ws_register_hello_cb(void (*cb)(void))
{
    my_ws.hello_cb = cb;
}

void commu_ws_register_audio_cb(void (*cb)(void *, int))
{
    my_ws.audio_cb = cb;
}

void commu_ws_register_tts_cb(void (*cb)(tts_status_t, char *))
{
    my_ws.tts_cb = cb;
}

void commu_ws_register_stt_cb(void (*cb)(char *))
{
    my_ws.stt_cb = cb;
}

void commu_ws_register_llm_cb(void (*cb)(char *, char *))
{
    my_ws.llm_cb = cb;
}

void commu_ws_register_ws_close_cb(void (*cb)(void))
{
    my_ws.ws_close_cb = cb;
}

void commu_ws_register_iot_cb(void (*cb)(char *, char *))
{
    my_ws.iot_cb = cb;
}
