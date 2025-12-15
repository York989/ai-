#include "bsp_sound.h"

/* i2c init define */
#define I2C_PORT    I2C_NUM_0
#define I2C_SCL_PIN GPIO_NUM_1
#define I2C_SDA_PIN GPIO_NUM_0
/* i2s init define*/
#define I2S_MCK_PIN GPIO_NUM_3
#define I2S_BCK_PIN GPIO_NUM_2
#define I2S_WS_PIN  GPIO_NUM_5
#define I2S_DO_PIN  GPIO_NUM_6
#define I2S_DI_PIN  GPIO_NUM_4


static i2c_master_bus_handle_t i2c_bus_handle;
static i2s_chan_handle_t spk_handle; // 发送通道：speaker
static i2s_chan_handle_t mic_handle; // 接收通道：microphone
static esp_codec_dev_handle_t codec_dev;
static float last_sound = 0.0;       // 最新音量

static void i2c_init(void)
{
    i2c_master_bus_config_t i2c_bus_config      = {0};
    i2c_bus_config.clk_source                   = I2C_CLK_SRC_DEFAULT;
    i2c_bus_config.i2c_port                     = I2C_PORT;
    i2c_bus_config.scl_io_num                   = I2C_SCL_PIN;
    i2c_bus_config.sda_io_num                   = I2C_SDA_PIN;
    i2c_bus_config.glitch_ignore_cnt            = 7;
    i2c_bus_config.flags.enable_internal_pullup = true; // 芯片内部上拉
    i2c_new_master_bus(&i2c_bus_config, &i2c_bus_handle);
}
static void i2s_init(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    // 还有一个参数,后期再加 TODO
    chan_cfg.auto_clear      = true;
    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(16, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
                     .mclk = I2S_MCK_PIN,
                     .bclk = I2S_BCK_PIN,
                     .dout = I2S_DO_PIN,
                     .din  = I2S_DI_PIN,
                     .ws   = I2S_WS_PIN,
                     },
    };
    std_cfg.clk_cfg.clk_src = I2S_CLK_SRC_DEFAULT;
    /* 创建通道 */
    i2s_new_channel(&chan_cfg, &spk_handle, &mic_handle);
    /* 配置通道 */
    i2s_channel_init_std_mode(spk_handle, &std_cfg);
    i2s_channel_init_std_mode(mic_handle, &std_cfg);
    i2s_channel_enable(spk_handle);
    i2s_channel_enable(mic_handle);
}

static void es8311_init(float sound, float gain)
{

    /* i2s配置 */
    audio_codec_i2s_cfg_t i2s_cfg = {
        .rx_handle = mic_handle,
        .tx_handle = spk_handle,
    };
    // 数据接口
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);


    /* i2c配置 */
    audio_codec_i2c_cfg_t i2c_cfg = {
        .addr       = ES8311_CODEC_DEFAULT_ADDR,
        .port       = I2C_PORT,
        .bus_handle = i2c_bus_handle};
    const audio_codec_ctrl_if_t *out_ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg); // 控制接口
    const audio_codec_gpio_if_t *gpio_if     = audio_codec_new_gpio();             // gpio配置

    /* 编码器接口 */
    es8311_codec_cfg_t es8311_cfg = {
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH,
        .ctrl_if    = out_ctrl_if,
        .gpio_if    = gpio_if,
        .pa_pin     = GPIO_NUM_7,
        .use_mclk   = true,
    };
    const audio_codec_if_t *out_codec_if = es8311_codec_new(&es8311_cfg);

    /* 创建设备 */
    esp_codec_dev_cfg_t dev_cfg = {
        .codec_if = out_codec_if,             // es8311_codec_new 获取到的接口实现
        .data_if  = data_if,                  // audio_codec_new_i2s_data 获取到的数据接口实现
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT // 设备同时支持录制和播放
    };
    codec_dev = esp_codec_dev_new(&dev_cfg);

    /* 设备参数配置 */
    esp_codec_dev_sample_info_t fs = {
        .sample_rate     = 16000,
        .channel         = 1,
        .bits_per_sample = 16,
    };
    esp_codec_dev_open(codec_dev, &fs);          // 开启设备

    last_sound = sound;
    esp_codec_dev_set_out_vol(codec_dev, sound); // 设定输出音量
    esp_codec_dev_set_in_gain(codec_dev, gain);  // 设定输入增益
}



void bsp_sound_init(float sound, float gain)
{
    i2c_init();               // i2c初始化
    i2s_init();               // i2s初始化
    es8311_init(sound, gain); // es8311初始化
}

esp_err_t bsp_sound_read(void *data, int size)
{
    if (codec_dev && data && size > 0)
    {
        return esp_codec_dev_read(codec_dev, data, size) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
    }
    return ESP_FAIL;
}

esp_err_t bsp_sound_write(void *data, int size)
{
    if (codec_dev && data && size > 0)
    {
        return esp_codec_dev_write(codec_dev, data, size) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
    }
    return ESP_FAIL;
}


void bsp_sound_set_mute(bool mute)
{
    if (mute == true)
    {
        esp_codec_dev_set_out_vol(codec_dev, 0); // 设定输出音量
    }
    else
    {
        esp_codec_dev_set_out_vol(codec_dev, last_sound); // 设定输出音量
    }
}
void bsp_sound_set_valume(int volume)
{
    last_sound = volume;
    esp_codec_dev_set_out_vol(codec_dev, volume); // 设定输出音量
}
