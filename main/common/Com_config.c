#include "Com_config.h"

Mqtt_cmd_status_e g_mqtt_cmd = NO_CMD;
Com_ota_t g_ota_id;
Ring_buf_t g_ring_buf;
app_state_t app_state = APP_STATE_IDLE;
audio_sr_buf_t my_sr  = {
     .is_feeding     = false,
     .is_waking      = false,
     .last_vad_state = VAD_SILENCE,
};
