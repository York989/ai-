#ifndef _COMMU_WS_H_
#define _COMMU_WS_H_


#include "Com_config.h"
#include "Com_debug.h"
#include "esp_crt_bundle.h"
#include "esp_websocket_client.h"
#include "stdio.h"





extern commu_ws_t my_ws;
void commu_ws_init(void);
void commu_ws_open_audio_channel(void);
void commu_ws_send_audio(uint8_t *data, size_t len);
void commu_ws_send_hello(void);
void commu_ws_send_wakeup(void);
void commu_ws_send_abort(void);
void commu_ws_send_start_listen(void);
void commu_ws_send_stop_listen(void);
void commu_ws_send_iot_descriptor(void);
void commu_ws_send_iot_state(void);
#endif // _COMMU_WS_H_
