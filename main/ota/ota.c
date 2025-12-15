#include "ota.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "cJSON.h"
#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_mac.h"
#include "nvs.h"

#define ACTIVATE_BIT (1 << 0)
#define TAG          "ota"
#define OTA_URL      "https://api.tenclass.net/xiaozhi/ota/"

static EventGroupHandle_t s_wifi_event_group; // 事件组句柄，用于等待WiFi连接事件
static char *output_buffer;                   // Buffer to store response of http request from event handler
static int output_len;                        // Stores number of bytes read

static esp_err_t _http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id)
    {
    case HTTP_EVENT_ERROR:
        ESP_LOGI(TAG, "HTTP_EVENT_ERROR");
        break;
    case HTTP_EVENT_ON_CONNECTED:
        ESP_LOGI(TAG, "HTTP_EVENT_ON_CONNECTED");
        break;
    case HTTP_EVENT_HEADER_SENT:
        ESP_LOGI(TAG, "HTTP_EVENT_HEADER_SENT");
        break;
    case HTTP_EVENT_ON_HEADER:
        ESP_LOGI(TAG, "HTTP_EVENT_ON_HEADER, key=%s,value=%s",
                 evt->header_key, evt->header_value);
        if (strcmp(evt->header_key, "Content-Length") == 0)
        {
            LOGI("收到头内容");
            if (output_buffer != NULL) // 释放之前的内存
            {
                free(output_buffer);
            }
            // atoi将“1241” >>> 1241，字符串数字转为整数
            output_buffer = (char *)malloc(atoi(evt->header_value) + 1); // +1 for '\0'
            output_len    = 0;                                           // 已存储的数据长度
        }
        break;
    case HTTP_EVENT_ON_DATA:
        LOGI("拼接一次数据");
        memcpy(output_buffer + output_len, evt->data, evt->data_len); // 追加数据到缓冲区
        output_len += evt->data_len;                                  // 更新已存储的数据长度
        break;
    case HTTP_EVENT_ON_FINISH:
        ESP_LOGI(TAG, "HTTP_EVENT_ON_FINISH");
        break;
    case HTTP_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED");
        break;
    case HTTP_EVENT_REDIRECT:
        ESP_LOGI(TAG, "HTTP_EVENT_REDIRECT");
        break;
    }
    return ESP_OK;
}

static char *ota_get_device_id(void)
{
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    // 需用malloc分配内存，否则局部函数调用结束会被释放
    char *mac_str = (char *)malloc(18); // 11:22:33:44:55:66[17个字符加上'\0']
    sprintf(mac_str,
            "%02x:%02x:%02x:%02x:%02x:%02x",
            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return mac_str;
}
static char *ota_get_client_id(void)
{
    // 先从nvs读取uuid
    nvs_handle_t handle;
    nvs_open("ota", NVS_READWRITE, &handle);
    size_t size = 0;
    nvs_get_str(handle, "uuid", NULL, &size);     // 读字符串需要读取两次: 1. 读长度 2. 根据长度读数据
    if (size > 0)                                 // 存在uuid
    {
        char *uuid = (char *)malloc(37);
        nvs_get_str(handle, "uuid", uuid, &size); // 读取真正的数据

        return uuid;
    }

    char *uuid = (char *)malloc(37); // 动态分配堆内存储uuid，记得释放
    // static char   uuid[37];   // 36 chars + '\0'
    unsigned char buffer[16];

    // 生成 16 字节随机数组
    // 如果你是 ESP32，强烈推荐使用 esp_random()
    for (int i = 0; i < 16; i++)
    {
        buffer[i] = esp_random() & 0xFF;
    }

    // 设置 UUID v4 标准格式
    buffer[6] = (buffer[6] & 0x0F) | 0x40; // version 4
    buffer[8] = (buffer[8] & 0x3F) | 0x80; // variant

    // 格式化输出
    sprintf(uuid, "%02x%02x%02x%02x-"
                  "%02x%02x-"
                  "%02x%02x-"
                  "%02x%02x-"
                  "%02x%02x%02x%02x%02x%02x",
            buffer[0],
            buffer[1],
            buffer[2],
            buffer[3],
            buffer[4],
            buffer[5],
            buffer[6],
            buffer[7],
            buffer[8],
            buffer[9],
            buffer[10],
            buffer[11],
            buffer[12],
            buffer[13],
            buffer[14],
            buffer[15]);

    // 存储uuid
    nvs_set_str(handle, "uuid", uuid);
    nvs_commit(handle); // 提交更改,相当于烧进去
    nvs_close(handle);  // 关闭句柄

    return uuid;
}
static void ota_add_request_header(esp_http_client_handle_t client)
{
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "User_Agent", "bread-compact-wifi-128X64/1.0.1");
    char *device_id = ota_get_device_id();
    esp_http_client_set_header(client, "Device-Id", device_id);
    char *client_id = ota_get_client_id();
    esp_http_client_set_header(client, "Client-Id", client_id);

    strlcpy(g_ota_id.Client_Id, client_id, sizeof(g_ota_id.Client_Id));
    strlcpy(g_ota_id.Device_Id, device_id, sizeof(g_ota_id.Device_Id));

    LOGW("device_id: %s", device_id); // 24:ec:4a:25:0d:44
    LOGW("client_id: %s", client_id); //

    free(device_id);
    free(client_id);
}
static char *ota_add_request_body(esp_http_client_handle_t client)
{

    cJSON *root = cJSON_CreateObject();              // 创建一个空的JSON对象

    cJSON *app = cJSON_CreateObject();               // 创建一个空的JSON对象
    cJSON_AddStringToObject(app, "version", "1.0.1");
    cJSON_AddStringToObject(app, "elf_sha256", esp_app_get_elf_sha256_str());
    cJSON_AddItemToObject(root, "application", app); // 将app对象添加到root对象中


    cJSON *board = cJSON_CreateObject();             // 创建一个空的JSON对象
    cJSON_AddStringToObject(board, "type", "bread-compact-wifi");
    cJSON_AddStringToObject(board, "name", "bread-compact-wifi-128X64");
    cJSON_AddStringToObject(board, "ssid", "atguigu");
    cJSON_AddNumberToObject(board, "rssi", -55);
    cJSON_AddNumberToObject(board, "channel", 1);
    cJSON_AddStringToObject(board, "ip", "192.168.1.1");
    cJSON_AddStringToObject(board, "mac", g_ota_id.Device_Id);
    cJSON_AddItemToObject(root, "board", board);                // 将board对象添加到root对象中

    char *json = cJSON_PrintUnformatted(root);                  // 将JSON对象转换为字符串
    esp_http_client_set_post_field(client, json, strlen(json)); // 设置POST请求的字段
    LOGI("请求体：%s", json);
    cJSON_Delete(root);                                         // 删除JSON对象
    return json;
}

bool ota_is_activate(void)
{
    cJSON *root = cJSON_ParseWithLength(output_buffer, output_len); // 解析JSON字符串
    if (root == NULL)
    {
        LOGE("JSON解析失败");
        return false;
    }
    cJSON *ws = cJSON_GetObjectItem(root, "websocket"); // 获取data对象
    if (ws)
    {
        cJSON *url   = cJSON_GetObjectItem(ws, "url");
        cJSON *token = cJSON_GetObjectItem(ws, "token");
        if (url && url->valuestring)
        {
            strlcpy(g_ota_id.ws_url, url->valuestring, sizeof(g_ota_id.ws_url));
        }
        if (token && token->valuestring)
        {
            strlcpy(g_ota_id.token, token->valuestring, sizeof(g_ota_id.token));
        }
        LOGW("websocket: %s token=%s", g_ota_id.ws_url, g_ota_id.token);
    }


    cJSON *activation = cJSON_GetObjectItem(root, "activation"); // 获取data对象
    bool ret          = true;
    if (activation)
    {
        cJSON *code = cJSON_GetObjectItem(activation, "code");
        if (code && code->valuestring)
        {
            strlcpy(g_ota_id.activate_code, code->valuestring, sizeof(g_ota_id.activate_code));
            LOGI("激活码: %s", g_ota_id.activate_code);
            ret = false; // 有激活码说明没有被激活
        }
    }
    cJSON_Delete(root);  // 删除JSON对象
    return ret;
}


void ota_task(void *)
{
    LOGW("ota任务开始");
    esp_http_client_config_t config = {
        .url               = OTA_URL,
        .method            = HTTP_METHOD_POST,
        .event_handler     = _http_event_handler,  // 回调函数
        .crt_bundle_attach = esp_crt_bundle_attach // 添加证书
    };
    /* 初始化客户端 */
    esp_http_client_handle_t client = esp_http_client_init(&config);

    /* 添加请求头 */
    ota_add_request_header(client);

    /* 添加请求体 */
    char *json_ptr = ota_add_request_body(client);

    while (1)
    {

        /* 发送请求 */
        // 阻塞式请求，直到数据完全返回
        esp_err_t err = esp_http_client_perform(client);

        if (ESP_OK == err)
        {
            int status_code = esp_http_client_get_status_code(client);
            LOGI("ota请求成功,状态码：%d", status_code);
            if (status_code == 200)                                       // 200 表示成功
            {
                LOGI("内容：%.*s", output_len, output_buffer);
                if (ota_is_activate())                                    // 没有激活码，为true，进入判断
                {
                    LOGI("设备已激活");
                    xEventGroupSetBits(s_wifi_event_group, ACTIVATE_BIT); // 发送事件
                    break;
                }
                LOGI("设备未激活");
            }
        }
        else
        {
            LOGE("ota请求失败,错误：%s", esp_err_to_name(err));
        }

        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
    free(json_ptr);
    free(output_buffer); // 释放内存
    LOGW("ota任务结束");
    vTaskDelete(NULL);
}


void ota_check(void)
{
    s_wifi_event_group = xEventGroupCreate(); // 创建事件组
    xTaskCreate(ota_task, "ota_check", 4 * 1024, NULL, 5, NULL);
    // 等待激活完成
    xEventGroupWaitBits(s_wifi_event_group, ACTIVATE_BIT, true, true, portMAX_DELAY); // 等待事件
    LOGW("激活完成");
}
