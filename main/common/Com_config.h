#ifndef _COM_CONFIG_H_
#define _COM_CONFIG_H_

#include "esp_task.h"
#include "esp_vad.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/ringbuf.h"
#include "freertos/task.h"
#include "stdint.h"

typedef enum {
    NO_CMD,
    AUDIO_ON_C2E,
    AUDIO_ON_E2C,
    AUDIO_OFF_C2E,
    AUDIO_OFF_E2C,
    VIDEO_ON_C2E,
    VIDEO_OFF_C2E,
} Mqtt_cmd_status_e;

typedef struct {
    bool is_feeding;
    bool is_waking;
    vad_state_t last_vad_state;
    void (*wake_up_cb)(void);
    void (*vad_change_cb)(vad_state_t);
    RingbufHandle_t ring_buffer;
} audio_sr_buf_t;

typedef enum {
    CLIENT_2_ESP,
    ESP_2_CLIENT
} Data_dir_e;

typedef struct
{
    char Device_Id[18];
    char Client_Id[37];
    char ws_url[40];
    char token[20];
    char activate_code[10];
} Com_ota_t;

typedef struct
{
    RingbufHandle_t sr_encode_buf;
    RingbufHandle_t encode_ws_buf;
    RingbufHandle_t ws_decode_buf;
} Ring_buf_t;

typedef struct
{
    bool is_encoding;
    bool is_decoding;
    RingbufHandle_t in_buf;
    RingbufHandle_t out_buf;
} Code_Ring_buf_t;

typedef enum {
    APP_STATE_IDLE = 0,
    APP_STATE_CONNECTING,
    APP_STATE_CONNECTED,
    APP_STATE_SPEAKING,
    APP_STATE_LISTENING,
} app_state_t;

typedef enum {
    TTS_START,
    TTS_SENTENCE_START,
    TTS_SENTENCE_END,
    TTS_STOP
} tts_status_t;


typedef struct {
    // 存储ws的连接状态
    bool is_connected;
    EventGroupHandle_t event_group;
    void (*hello_cb)(void);
    void (*audio_cb)(void *, int);
    void (*stt_cb)(char *);
    void (*tts_cb)(tts_status_t, char *);
    void (*llm_cb)(char *, char *);
    void (*ws_close_cb)(void);
    void (*iot_cb)(char *, char *);
} commu_ws_t;

typedef enum {
    BRIGHT_LIGHT_LEVEL_1 = 1,
    BRIGHT_LIGHT_LEVEL_2,
    BRIGHT_LIGHT_LEVEL_3,
    BRIGHT_LIGHT_LEVEL_4,
    BRIGHT_LIGHT_LEVEL_5,
} bright_light_level_t;


typedef enum {
    LLM_LABLE,
    XIAOZHI_LABLE,
    SPEAK_LABLE,
    QR_LABLE,
    FIXED_LABEL
} display_label_e;


extern app_state_t app_state;
extern Com_ota_t g_ota_id;
extern Mqtt_cmd_status_e g_mqtt_cmd;
extern Ring_buf_t g_ring_buf;
extern audio_sr_buf_t my_sr;


#endif // _COM_CONFIG_H_
