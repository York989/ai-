#include "audio_encode.h"
#include "freertos/idf_additions.h"

static Code_Ring_buf_t g_enc_Rbuf = {
    .is_encoding = false,
    .in_buf      = NULL,
    .out_buf     = NULL,
};

static esp_audio_enc_handle_t encoder = NULL;

void audio_encoder_task(void *arg);

void audio_encode_init(void)
{
    esp_opus_enc_config_t opus_cfg = {
        .sample_rate      = 16000,
        .channel          = 1,
        .bitrate          = 32000,
        .bits_per_sample  = 16,
        .frame_duration   = ESP_OPUS_ENC_FRAME_DURATION_60_MS,
        .application_mode = ESP_OPUS_ENC_APPLICATION_AUDIO,
        .enable_fec       = false,
        .enable_dtx       = false,
        .enable_vbr       = false,

    };
    esp_opus_enc_open(&opus_cfg, sizeof(esp_opus_enc_config_t), &encoder);
}

void audio_encode_start(RingbufHandle_t in_buffer, RingbufHandle_t out_buffer)
{
    g_enc_Rbuf.is_encoding = true;
    g_enc_Rbuf.in_buf      = in_buffer;
    g_enc_Rbuf.out_buf     = out_buffer;

    xTaskCreatePinnedToCoreWithCaps(audio_encoder_task,
                                    "audio_encoder",
                                    30 * 1024,
                                    NULL,
                                    5,
                                    NULL,
                                    0, // 绑定到cpu核心 1
                                    MALLOC_CAP_SPIRAM);
}

void copy_from_ringbuf(RingbufHandle_t ringbuf, uint8_t *buf, int size)
{

    // 每次读取从缓冲区读取的数据由in_size大小决定
    // xRingbufferReceive();不行，因为这个函数读取的数据长度是缓冲区的大小
    // - 如果缓冲区里有 100 字节，它就把 real_size 设为 100。
    // - 如果缓冲区里有 2000 字节，它就把 real_size 设为 2000。
    // 因此需要使用xRingbufferReceiveUpTo()函数，该函数可以指定读取的数据长度
    while (size > 0)
    {
        size_t real_size = 0;
        void *data       = xRingbufferReceiveUpTo(ringbuf, &real_size, portMAX_DELAY, size);
        memcpy(buf, data, real_size);
        vRingbufferReturnItem(ringbuf, data);
        size -= real_size; // 更新待读取的数据长度，如果读到环形缓冲区末尾，需要从头开始
        buf  += real_size; // 更新目标缓冲区指针
    }
}

void audio_encoder_task(void *arg)
{
    LOGW("编码任务启动");

    // Get needed buffer size and prepare memory
    int in_size = 0, out_size = 0;
    esp_opus_enc_get_frame_size(encoder, &in_size, &out_size);

    uint8_t *in_data  = heap_caps_malloc(in_size, MALLOC_CAP_SPIRAM);
    uint8_t *out_data = heap_caps_malloc(out_size, MALLOC_CAP_SPIRAM);

    // 分配输入输出帧
    esp_audio_enc_in_frame_t in_frame = {
        .buffer = in_data,
        .len    = in_size,
    };
    esp_audio_enc_out_frame_t out_frame = {
        .buffer = out_data,
        .len    = out_size,
    };

    while (g_enc_Rbuf.is_encoding)
    {
        // 从环形缓冲区读取数据，copy到in_data
        copy_from_ringbuf(g_enc_Rbuf.in_buf, in_data, in_size);
        esp_opus_enc_process(encoder, &in_frame, &out_frame);

        // 将编码后的数据写入环形缓冲区
        xRingbufferSend(g_enc_Rbuf.out_buf, out_frame.buffer, out_frame.encoded_bytes, 0);
        // printf("%d %ld\n", out_size, out_frame.encoded_bytes);
    }

    free(in_data);
    free(out_data);
    vTaskDelete(NULL);
}
