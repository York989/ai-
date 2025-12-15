#include "call_back_func.h"

#define HELLO_RECV_BIT (1 << 0)

EventGroupHandle_t hello_evt_group;
static int last_color[3] = {125, 125, 125};

void upload_task(void *args);

void creat_ring_buffer(void)
{
    LOGI("创建环形缓冲区");
    g_ring_buf.sr_encode_buf = xRingbufferCreateWithCaps(16 * 1024, RINGBUF_TYPE_BYTEBUF, MALLOC_CAP_SPIRAM);
    g_ring_buf.encode_ws_buf = xRingbufferCreateWithCaps(16 * 1024, RINGBUF_TYPE_NOSPLIT, MALLOC_CAP_SPIRAM);
    g_ring_buf.ws_decode_buf = xRingbufferCreateWithCaps(16 * 1024, RINGBUF_TYPE_NOSPLIT, MALLOC_CAP_SPIRAM);
}


void wifi_succ_cb(void)
{
    hello_evt_group = xEventGroupCreate();



    LOGI("ota 检查开始");
    ota_check();

    creat_ring_buffer(); // 创建环形缓冲区

    // 语音模型
    LOGI("audio_sr 初始化开始");
    audio_sr_init();
    LOGI("audio_sr 启动开始");
    audio_sr_start(g_ring_buf.sr_encode_buf, wake_up_cb, vad_change_cb);

    // 编码器
    LOGI("audio_encode 初始化开始");
    audio_encode_init();
    LOGI("audio_encode 启动开始");
    audio_encode_start(g_ring_buf.sr_encode_buf, g_ring_buf.encode_ws_buf);



    // 解码器
    LOGI("audio_decode 初始化开始");
    audio_decode_init();
    LOGI("audio_decode 启动开始");
    audio_decode_start(g_ring_buf.ws_decode_buf);

    // websocket初始化
    display_show_fixedText("连接小智中...");
    LOGI("websocket 初始化开始");
    commu_ws_init();
    commu_ws_register_hello_cb(hello_cb);
    commu_ws_register_audio_cb(audio_cb);
    commu_ws_register_tts_cb(tts_cb);
    commu_ws_register_stt_cb(stt_cb);
    commu_ws_register_llm_cb(llm_cb);
    commu_ws_register_ws_close_cb(ws_close_cb);
    commu_ws_register_iot_cb(iot_cb);

    // 9. 创建上传任务
    LOGI("创建上传任务");
    xTaskCreate(upload_task, "upload_task", 4096, NULL, 5, NULL);

    display_create_labels(XIAOZHI_LABLE);
    display_create_labels(SPEAK_LABLE);
    display_show_speakerText("zzzzZZZZ");
    display_show_xiaozhiText("说“你好小智”来唤醒我！");
    display_show_fixedText("Hello,York!\n你好,高扬!");
    display_show_emoji("sleepy");

    // LOGI("websocket 启动开始");
    // commu_ws_start();
    // 测试任务创建
    // xTaskCreate(task_test, "test", 2048, NULL, 5, NULL);
}

void upload_task(void *args)
{
    while (1)
    {
        size_t len = 0;
        void *data = xRingbufferReceive(g_ring_buf.encode_ws_buf, &len, portMAX_DELAY);
        if (app_state == APP_STATE_LISTENING && data && len > 0)
        {
            commu_ws_send_audio(data, len);
        }
        vRingbufferReturnItem(g_ring_buf.encode_ws_buf, data);
    }
}

void wake_up_cb(void)
{
    LOGI("唤醒");
    switch (app_state)
    {
    case APP_STATE_IDLE:
        // LOGI("APP_STATE_IDLE");
        if (!my_ws.is_connected)
        {
            app_state = APP_STATE_CONNECTING;
            commu_ws_open_audio_channel();
            app_state = APP_STATE_CONNECTED;

            // 发送hello信息
            commu_ws_send_hello();

            // 等待响应成功
            xEventGroupWaitBits(hello_evt_group, HELLO_RECV_BIT, pdTRUE, pdTRUE, portMAX_DELAY);
            LOGE("hello 响应成功");
        }
        break;
    case APP_STATE_SPEAKING:
        LOGI("APP_STATE_SPEAKING");
        // display_show_speakerText("zzzzZZZZ");
        // display_show_xiaozhiText("说“你好小智”叫醒我~");
        // display_show_emoji("sleepy");
        // bsp_lcd_set_brightness(BRIGHT_LIGHT_LEVEL_1);
        // bsp_led_off();
        commu_ws_send_abort(); // 小智讲话的时候，用户可以重新唤醒然后发一个终止命令，然后重新开始对话
        break;
    default:
        break;
    }

    // 发送唤醒词
    commu_ws_send_wakeup();
    app_state = APP_STATE_IDLE;
}

static int vad_speech_counter = 0; // 添加计数器变量
void vad_change_cb(vad_state_t vad_state)
{
    if (vad_state != VAD_SILENCE)
    {
        LOGW("有人说话");
    }

    // 打印vad_state和app_state
    // LOGE("vad_state: %d, app_state: %d", vad_state, app_state);
    if (vad_state == VAD_SPEECH && app_state == APP_STATE_SPEAKING)
    {
        vad_speech_counter++; // 每次检测到语音时，计数器加1
        if (vad_speech_counter >= 3)
        {
            app_state          = APP_STATE_IDLE;
            vad_speech_counter = 0;
        }
    }

    if (vad_state == VAD_SPEECH && app_state != APP_STATE_SPEAKING)
    {
        // if (vad_state == VAD_SPEECH)
        // {
        // 开始监听
        LOGE("开始监听========");
        vad_speech_counter = 0;
        commu_ws_send_start_listen();
        display_show_speakerText("zzzzZZZZ");
        display_show_xiaozhiText("小智聆听中...");
        display_show_emoji("delicious");
        app_state = APP_STATE_LISTENING;
    }
    else if (vad_state == VAD_SILENCE && app_state == APP_STATE_LISTENING)
    {
        // 停止监听
        // LOGE("停止监听");
        commu_ws_send_stop_listen();
        app_state = APP_STATE_IDLE;
    }
}


void hello_cb(void)
{
    xEventGroupSetBits(hello_evt_group, HELLO_RECV_BIT);
    commu_ws_send_iot_descriptor();
    commu_ws_send_iot_state();
}


void audio_cb(void *data, int len)
{
    // LOGW("收到音频数据");
    xRingbufferSend(g_ring_buf.ws_decode_buf, data, len, portMAX_DELAY);
}


void tts_cb(tts_status_t tts_state, char *tts)
{
    if (tts == NULL)
    {
        LOGI("tts: (null)");
    }
    display_show_xiaozhiText(tts);
    if (tts_state == TTS_SENTENCE_START)
    {
        app_state = APP_STATE_SPEAKING;
    }
    else if (tts_state == TTS_STOP || tts_state == TTS_SENTENCE_END)
    {
        app_state = APP_STATE_IDLE;
    }
}
void stt_cb(char *stt)
{
    // LOGI("stt: %s", stt);
    display_show_speakerText(stt);
}
void llm_cb(char *text, char *emotion)
{
    // LOGI("llm: %s  %s", text, emotion);
    display_show_emoji(emotion);
}

void ws_close_cb(void)
{
    my_sr.is_waking = false;
    display_show_speakerText("zzzzZZZZ");
    display_show_xiaozhiText("说“你好小智”叫醒我~");
    display_show_emoji("sleepy");
    bsp_lcd_set_brightness(BRIGHT_LIGHT_LEVEL_1);
    bsp_led_off();
}
void iot_cb(char *method, char *params)
{
    if (strcmp(method, "SetMute") == 0)
    {
        cJSON *root     = cJSON_Parse(params);
        cJSON *muteItem = cJSON_GetObjectItem(root, "mute");

        bool mute = cJSON_IsTrue(muteItem); // 获取bool值

        bsp_sound_set_mute(mute);

        cJSON_Delete(root);
    }
    else if (strcmp(method, "SetVolume") == 0)
    {
        cJSON *root       = cJSON_Parse(params);
        cJSON *volumeItem = cJSON_GetObjectItem(root, "volume");

        bsp_sound_set_valume(volumeItem->valueint);

        cJSON_Delete(root);
    }
    else if (strcmp(method, "SetBrightness") == 0)
    {
        cJSON *root       = cJSON_Parse(params);
        cJSON *volumeItem = cJSON_GetObjectItem(root, "brightness");

        bsp_lcd_set_brightness((bright_light_level_t)volumeItem->valueint);

        cJSON_Delete(root);
    }
    else if (strcmp(method, "SetColor") == 0)
    {
        cJSON *root = cJSON_Parse(params);

        cJSON *rItem = cJSON_GetObjectItem(root, "red");
        cJSON *gItem = cJSON_GetObjectItem(root, "green");
        cJSON *bItem = cJSON_GetObjectItem(root, "blue");

        last_color[0] = rItem->valueint;
        last_color[1] = gItem->valueint;
        last_color[2] = bItem->valueint;

        bsp_led_on(rItem->valueint, gItem->valueint, bItem->valueint);

        cJSON_Delete(root);
    }
    else if (strcmp(method, "SetPower") == 0)
    {
        cJSON *root      = cJSON_Parse(params);
        cJSON *powerItem = cJSON_GetObjectItem(root, "power");

        bool power = cJSON_IsTrue(powerItem); // 获取bool值

        if (power)
        {
            bsp_led_on(last_color[0], last_color[1], last_color[2]);
        }
        else
        {
            bsp_led_off();
        }

        cJSON_Delete(root);
    }
}
