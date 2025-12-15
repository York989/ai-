#include "commu_ws.h"
#include "cJSON.h"
#include "iot.h"
#include "ota.h"
#include <stdlib.h>

#define WS_CONNECTED_BIT (1 << 0)
#define TAG              "COMMU_WS"


commu_ws_t my_ws;

static esp_websocket_client_handle_t client;

static void text_process_handle(char *text, int len);
static void websocket_event_handler(void *handler_args,
                                    esp_event_base_t base,
                                    int32_t event_id,
                                    void *event_data);
void commu_ws_init(void)
{
    esp_websocket_client_config_t websocket_cfg = {
        .uri                  = g_ota_id.ws_url,              // ota阶段，服务器返回的wss地址
        .crt_bundle_attach    = esp_crt_bundle_attach,        // wss需要验证
        .network_timeout_ms   = 5000,                         // 网络超时时间
        .reconnect_timeout_ms = 5000,                         // 重连超时时间
        .transport            = WEBSOCKET_TRANSPORT_OVER_SSL, // 传输协议
        .buffer_size          = 2 * 1024,                     // 缓冲区大小
    };

    client = esp_websocket_client_init(&websocket_cfg);

    char *auth = NULL;
    asprintf(&auth, "Bearer %s", g_ota_id.token);

    esp_websocket_client_append_header(client, "Authorization", auth);
    esp_websocket_client_append_header(client, "Protocol-Version", "1");
    esp_websocket_client_append_header(client, "Device-Id", g_ota_id.Device_Id);
    esp_websocket_client_append_header(client, "Client-Id", g_ota_id.Client_Id);

    // 打印查看id和token
    LOGE("Device-Id: %s", g_ota_id.Device_Id);
    LOGE("Client-Id: %s", g_ota_id.Client_Id);
    LOGE("Token: %s", g_ota_id.token);
    LOGE("ws_url: %s", g_ota_id.ws_url);

    free(auth);

    esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)client

    );

    my_ws.event_group = xEventGroupCreate();
}

void commu_ws_open_audio_channel(void)
{

    if (client && !esp_websocket_client_is_connected(client))
    {
        esp_websocket_client_start(client);
        LOGW("链接中");
        // 等待链接成功
        xEventGroupWaitBits(my_ws.event_group, WS_CONNECTED_BIT, pdTRUE, pdTRUE, portMAX_DELAY);
        LOGW("链接成功");
    }
}

// =================== send state/text ============================================================
void commu_ws_send_text(char *text)
{
    if (client && esp_websocket_client_is_connected(client) && text && strlen(text) > 0)
    {
        esp_websocket_client_send_text(client, text, strlen(text), portMAX_DELAY);
    }
}

void commu_ws_send_audio(uint8_t *data, size_t len)
{
    if (client && esp_websocket_client_is_connected(client) && data && len > 0)
    {
        // 发送二进制数据
        // LOGW("发送音频数据");
        esp_websocket_client_send_bin(client, (char *)data, len, portMAX_DELAY);
    }
}

void commu_ws_send_hello(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "hello");
    cJSON_AddNumberToObject(root, "version", 1);
    cJSON_AddStringToObject(root, "transport", "websocket");

    cJSON *features = cJSON_CreateObject();
    cJSON_AddBoolToObject(features, "mcp", true);
    cJSON_AddItemToObject(root, "features", features);

    cJSON *params = cJSON_CreateObject();
    cJSON_AddStringToObject(params, "format", "opus");
    cJSON_AddNumberToObject(params, "sample_rate", 16000);
    cJSON_AddNumberToObject(params, "channels", 1);
    cJSON_AddNumberToObject(params, "frame_duration", 60);
    cJSON_AddItemToObject(root, "audio_params", params);

    char *json = cJSON_PrintUnformatted(root);

    commu_ws_send_text(json);

    cJSON_Delete(root);
}

void commu_ws_send_wakeup(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "listen");
    cJSON_AddStringToObject(root, "state", "detect");
    cJSON_AddStringToObject(root, "text", "你好,苏小智");

    char *json = cJSON_PrintUnformatted(root);
    commu_ws_send_text(json);
    cJSON_Delete(root);
}

void commu_ws_send_abort(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "abort");
    cJSON_AddStringToObject(root, "reason", "wake_word_detected");

    char *json = cJSON_PrintUnformatted(root);
    commu_ws_send_text(json);
    cJSON_Delete(root);
}
void commu_ws_send_start_listen(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "listen");
    cJSON_AddStringToObject(root, "state", "start");
    cJSON_AddStringToObject(root, "mode", "manual");

    char *json = cJSON_PrintUnformatted(root);
    commu_ws_send_text(json);
    cJSON_Delete(root);
}
void commu_ws_send_stop_listen(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "listen");
    cJSON_AddStringToObject(root, "state", "stop");

    char *json = cJSON_PrintUnformatted(root);
    commu_ws_send_text(json);
    cJSON_Delete(root);
}


void commu_ws_send_iot_descriptor(void)
{
    commu_ws_send_text(iot_get_descriptor());
}

void commu_ws_send_iot_state(void)
{
    commu_ws_send_text(iot_get_state());
}

// ============================ handle ============================================================
static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;
    switch (event_id)
    {
    case WEBSOCKET_EVENT_BEGIN:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_BEGIN");
        my_ws.is_connected = false;
        break;
    case WEBSOCKET_EVENT_CONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_CONNECTED");
        my_ws.is_connected = true;
        xEventGroupSetBits(my_ws.event_group, WS_CONNECTED_BIT);
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
        my_ws.is_connected = false;
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DISCONNECTED");
        break;
    case WEBSOCKET_EVENT_DATA:
        // ESP_LOGI(TAG, "WEBSOCKET_EVENT_DATA");
        // ESP_LOGI(TAG, "Received opcode=%d", data->op_code);
        my_ws.is_connected = true;
        if (data->op_code == 0x2)
        { // Opcode 0x2 indicates binary data
            // LOGI("收到音频数据");
            if (my_ws.audio_cb)
            {
                my_ws.audio_cb((void *)data->data_ptr, data->data_len);
            }
        }
        else if (data->op_code == 0x08 && data->data_len == 2)
        {
            LOGW("收到结束信号");
        }
        else if (data->op_code == 0x01)
        {
            // LOGW("收到文本信号");
            // LOGE("文本：%.*s\n\n", data->data_len, (char *)data->data_ptr);
            text_process_handle((char *)data->data_ptr, data->data_len);
        }
        else
        {
            LOGW("收到其他信号");
        }
        break;
    case WEBSOCKET_EVENT_ERROR:
        ESP_LOGE(TAG, "WEBSOCKET_EVENT_ERROR");
        my_ws.is_connected = false;
        break;
    case WEBSOCKET_EVENT_FINISH:
        my_ws.is_connected = false;
        if (my_ws.ws_close_cb)
        {
            my_ws.ws_close_cb();
        }
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_FINISH");

        break;
    }
}


static void text_process_handle(char *text, int len)
{
    LOGI("收到文本：%.*s", len, text);
    cJSON *root = cJSON_ParseWithLength(text, len);
    if (root == NULL)
        return;

    cJSON *typeItem = cJSON_GetObjectItem(root, "type");
    if (typeItem == NULL)
        return;

    char *type = typeItem->valuestring;

    if (strcmp(type, "hello") == 0)
    {
        if (my_ws.hello_cb)
        {
            LOGW("收到hello信号");
            my_ws.hello_cb();
        }
    }
    else if (strcmp(type, "stt") == 0)
    {
        if (my_ws.stt_cb)
        {
            cJSON *dataItem = cJSON_GetObjectItem(root, "text");
            if (dataItem == NULL)
            {
                LOGE("stt_cb: 语音转文字失败");
                return;
            }
            my_ws.stt_cb(dataItem->valuestring);
        }
    }
    else if (strcmp(type, "tts") == 0)
    {
        if (my_ws.tts_cb)
        {
            cJSON *dataItem  = cJSON_GetObjectItem(root, "text");
            cJSON *stateItem = cJSON_GetObjectItem(root, "state");
            char *state      = stateItem->valuestring;

            tts_status_t tts_state = TTS_SENTENCE_START;
            if (strcmp(state, "start") == 0)
            {
                LOGE("tts_cb: 开始");
                tts_state = TTS_START;
            }
            else if (strcmp(state, "stop") == 0)
            {
                LOGE("tts_cb: 停止");
                tts_state = TTS_STOP;
            }
            else if (strcmp(state, "sentence_start") == 0)
            {
                LOGE("tts_cb: 句子开始");
                tts_state = TTS_SENTENCE_START;
            }
            else if (strcmp(state, "sentence_end") == 0)
            {
                LOGE("tts_cb: 句子结束");
                tts_state = TTS_SENTENCE_END;
            }

            if (dataItem == NULL)
            {
                // LOGE("tts_cb: 文字转语音失败");
                my_ws.tts_cb(tts_state, "");
            }
            else
            {
                // LOGW("tts_cb: %s", dataItem->valuestring);
                my_ws.tts_cb(tts_state, dataItem->valuestring);
            }
        }
    }
    else if (strcmp(type, "llm") == 0)
    {
        if (my_ws.llm_cb)
        {
            cJSON *textItem    = cJSON_GetObjectItem(root, "text");
            cJSON *emotionItem = cJSON_GetObjectItem(root, "emotion");
            my_ws.llm_cb(textItem->valuestring, emotionItem->valuestring);
        }
    }
    else if (strcmp(type, "iot") == 0)
    {
        cJSON *commandsItem = cJSON_GetObjectItem(root, "commands");
        int size            = cJSON_GetArraySize(commandsItem);
        for (int i = 0; i < size; i++)
        {
            cJSON *commandItem = cJSON_GetArrayItem(commandsItem, i);
            char *method       = cJSON_GetObjectItem(commandItem, "method")->valuestring;
            // char *params = cJSON_GetObjectItem(commmandItem, "parameters")->valuestring;  // 错误  {}
            char *params = cJSON_PrintUnformatted(cJSON_GetObjectItem(commandItem, "parameters"));
            if (my_ws.iot_cb)
            {
                my_ws.iot_cb(method, params);
            }
        }
    }

    cJSON_Delete(root);
}
