#include "audio_decode.h"

#include "bsp_sound.h"

static esp_audio_dec_handle_t decoder;

static Code_Ring_buf_t g_dec_Rbuf = {
    .is_decoding = false,
    .in_buf      = NULL,
    .out_buf     = NULL,
};

void audio_decode_task(void *arg);

// 通用api使用
void audio_decode_init(void)
{
    esp_opus_dec_register(); // 注册opus解码器
    esp_opus_dec_cfg_t opus_cfg = {.sample_rate    = 16000,
                                   .channel        = 1,
                                   .frame_duration = ESP_OPUS_DEC_FRAME_DURATION_60_MS,
                                   .self_delimited = false};

    esp_audio_dec_cfg_t dec_cfg = {.type   = ESP_AUDIO_TYPE_OPUS,
                                   .cfg    = &opus_cfg,
                                   .cfg_sz = sizeof(opus_cfg)};

    esp_audio_dec_open(&dec_cfg, &decoder);
}

void audio_decode_start(RingbufHandle_t in_buf)
{
    g_dec_Rbuf.is_decoding = true;
    g_dec_Rbuf.in_buf      = in_buf;

    xTaskCreatePinnedToCoreWithCaps(audio_decode_task,
                                    "audio_decode",
                                    30 * 1024,
                                    NULL,
                                    5,
                                    NULL,
                                    1,
                                    MALLOC_CAP_SPIRAM);
}

void audio_decode_task(void *arg)
{
    esp_audio_dec_in_raw_t in_frame = {};

    esp_audio_dec_out_frame_t out_frame = {
        .buffer = heap_caps_malloc(32 * 1024, MALLOC_CAP_SPIRAM),
        .len    = 32 * 1024};

    while (g_dec_Rbuf.is_decoding)
    {
        in_frame.buffer = xRingbufferReceive(g_dec_Rbuf.in_buf, (size_t *)&in_frame.len, portMAX_DELAY);
        // 存储环形缓冲区数据的原始指针，方便后续的归还
        void *raw_buffer = in_frame.buffer;


        while (in_frame.len)
        {
            // 一次只能解一帧数据
            esp_audio_dec_process(decoder, &in_frame, &out_frame);

            in_frame.len    -= in_frame.consumed;
            in_frame.buffer += in_frame.consumed;

            bsp_sound_write(out_frame.buffer, out_frame.decoded_size);
        }
        vRingbufferReturnItem(g_dec_Rbuf.in_buf, raw_buffer);
    }
    free(out_frame.buffer);
    vTaskDelete(NULL);
}
