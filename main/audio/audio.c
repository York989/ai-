#include "audio.h"



static const esp_afe_sr_iface_t *afe_handle;
static esp_afe_sr_data_t *afe_data;

static int feed_chunksize;
static int feed_nch;
static int feed_bufsize;
static int16_t *feed_buffer;

void feed_task(void *args)
{
    LOGI("feed任务开始执行");


    feed_chunksize = afe_handle->get_feed_chunksize(afe_data);    // 获取单个通道的音频数据大小[喂给模型的长度]
    feed_nch       = afe_handle->get_feed_channel_num(afe_data);  // 音频的通道数
    feed_bufsize   = feed_chunksize * feed_nch * sizeof(int16_t); // 通道数*单个通道的音频数据大小[喂给模型的长度] = 缓冲区大小[外部内存]
    feed_buffer    = (int16_t *)heap_caps_malloc(feed_bufsize, MALLOC_CAP_SPIRAM);
    // 用logi打印输出3个值
    LOGI("feed_chunksize: %d, feed_nch: %d, feed_bufsize: %d",
         feed_chunksize,
         feed_nch,
         feed_bufsize);

    // 计数器，用于定期让出控制权
    // int counter = 0;
    while (my_sr.is_feeding)
    {
        if (ESP_OK == bsp_sound_read(feed_buffer, feed_bufsize))
        {
            afe_handle->feed(afe_data, feed_buffer);
        }

        // 每处理一定次数的数据就让出控制权，避免看门狗超时
        // counter++;
        // if (counter >= 20)
        // {
        //     vTaskDelay(1); // 让出控制权1个tick
        //     counter = 0;
        // }
    }
    free(feed_buffer);
    LOGW("feed任务结束");
    vTaskDelete(NULL);
}


static afe_fetch_result_t *result;
static int16_t *processed_audio;
static wakenet_state_t wakeup_state;
static vad_state_t vad_state;

void fetch_task(void *args)
{
    LOGI("fetch任务开始执行");

    while (my_sr.is_feeding)
    {

        result          = afe_handle->fetch(afe_data); // 取出sr处理后的结果
        processed_audio = result->data;                // 处理后的音频数据
        wakeup_state    = result->wakeup_state;        // 唤醒状态
        vad_state       = result->vad_state;           // 语音活动状态
        if (wakeup_state == WAKENET_DETECTED)
        {
            LOGI("唤醒成功");
            my_sr.is_waking = true; // 唤醒成功
            if (my_sr.wake_up_cb)
            {
                LOGW("唤醒调用");
                my_sr.wake_up_cb();
            }
            else
            {
                LOGE("没有设置唤醒回调函数");
            }
        }
        if (my_sr.is_waking) // 如果已经唤醒, 则开始处理 vad
        {
            if (vad_state != my_sr.last_vad_state)
            {
                my_sr.vad_change_cb(vad_state); // 调用vad回调函数
                my_sr.last_vad_state = vad_state;
            }
        }

        // if vad cache is exists, please attach the cache to the front of processed_audio to avoid
        // data loss
        // 如果一个人说“你好”，说完“你”才检测到开始讲话，从“好”开始处理数据，会导致“你”被丢失，
        // 所以需要把“你”的数据放到前面，“你”在的数据在哪呢？
        // 就在vad_cache_size中，这是前置的缓冲区
        if (my_sr.is_waking && vad_state == VAD_SPEECH) // 如果已经唤醒, 并且检测到语音
        {
            if (result->vad_cache_size > 0)
            {
                int16_t *vad_cache = result->vad_cache;
                xRingbufferSend(my_sr.ring_buffer, vad_cache, result->vad_cache_size, 0);
            }
            // 把处理后的音频数据放到环形缓冲区中，喂和抓尽量不阻塞
            if (my_sr.ring_buffer)
            {
                xRingbufferSend(my_sr.ring_buffer, processed_audio, result->data_size, 0);
            }
        }
    }
    LOGW("fetch任务结束");
    vTaskDelete(NULL);
}

void audio_sr_start(RingbufHandle_t buf,
                    void (*wake_up_cb)(void),
                    void (*vad_change_cb)(vad_state_t))
{

    if (wake_up_cb)
    {
        LOGW("wake回调注册");
        my_sr.wake_up_cb = wake_up_cb;
    }
    if (vad_change_cb)
    {
        LOGW("vad回调注册");
        my_sr.vad_change_cb = vad_change_cb;
    }

    my_sr.ring_buffer    = buf;         // 外部创建的环形缓冲区,用于接收模型处理完后的音频数据
    my_sr.is_feeding     = true;        // 开始喂数据
    my_sr.is_waking      = false;       // 默认未唤醒
    my_sr.last_vad_state = VAD_SILENCE; // 默认未检测到语音

    /* 创建两个任务, 第一个任务从es8311读取数据, 向缓冲区放 */
    // xTaskCreateWithCaps(feed_task, "feed", 8 * 1024, NULL, 5, NULL, MALLOC_CAP_SPIRAM);
    // xTaskCreateWithCaps(fetch_task, "fetch", 6 * 1024, NULL, 5, NULL, MALLOC_CAP_SPIRAM);
    xTaskCreatePinnedToCoreWithCaps(feed_task, "feed", 8 * 1024, NULL, 5, NULL, 0, MALLOC_CAP_SPIRAM);
    xTaskCreatePinnedToCoreWithCaps(fetch_task, "fetch", 6 * 1024, NULL, 5, NULL, 1, MALLOC_CAP_SPIRAM);
}

void audio_sr_init(void)
{
    // 初始化音频模型，参数：存储模型的flash分区的名字
    srmodel_list_t *models = esp_srmodel_init("model");
    // 初始化音频配置，参数：
    // 1. 通道排列，2. 模型列表，3. AFE类型 4. AFE模式[低功耗，高性能]
    afe_config_t *afe_config = afe_config_init("M", models, AFE_TYPE_SR, AFE_MODE_LOW_COST);
    /* 一些其他配置 */
    // 唤醒相关
    afe_config->wakenet_init = true;
    afe_config->wakenet_mode = DET_MODE_95; // 唤醒模式。值越大越容易唤醒[误唤醒]
    // vad语言检测相关
    afe_config->vad_init = true;
    afe_config->vad_mode = VAD_MODE_1; // 值越大越敏感

    /* 其他 */
    afe_config->aec_init = false;                            // aec回声消除
    afe_config->ns_init  = true;                             // 噪声抑制(关闭)
    afe_config->se_init  = false;                            // 语言增强

    afe_handle = esp_afe_handle_from_config(afe_config);     // 获取句柄
    afe_data   = afe_handle->create_from_config(afe_config); // 创建实例
}
