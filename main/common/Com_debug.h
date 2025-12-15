#ifndef __COM_DEBUG_H
#define __COM_DEBUG_H

#include "esp_log.h"
#include "string.h"

#define DEBUG 1

#if (DEBUG == 1)

#define LOGE(format, ...)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        char tag[100];                                                                                                 \
        sprintf(tag, "[%20s:%4d]", __FILENAME__, __LINE__);                                                            \
        ESP_LOGE(tag, format, ##__VA_ARGS__);                                                                          \
    } while (0)
#define LOGW(format, ...)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        char tag[100];                                                                                                 \
        sprintf(tag, "[%20s:%4d]", __FILENAME__, __LINE__);                                                            \
        ESP_LOGW(tag, format, ##__VA_ARGS__);                                                                          \
    } while (0)

#define LOGI(format, ...)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        char tag[100];                                                                                                 \
        sprintf(tag, "[%20s:%4d]", __FILENAME__, __LINE__);                                                            \
        ESP_LOGI(tag, format, ##__VA_ARGS__);                                                                          \
    } while (0)

#define LOGD(format, ...)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        char tag[100];                                                                                                 \
        sprintf(tag, "[%20s:%4d]", __FILENAME__, __LINE__);                                                            \
        ESP_LOGD(tag, format, ##__VA_ARGS__);                                                                          \
    } while (0)

#define LOGV(format, ...)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        char tag[100];                                                                                                 \
        sprintf(tag, "[%20s:%4d]", __FILENAME__, __LINE__);                                                            \
        ESP_LOGV(tag, format, ##__VA_ARGS__);                                                                          \
    } while (0)
#else
#define LOGE(format, ...)
#define LOGW(format, ...)
#define LOGI(format, ...)
#define LOGD(format, ...)
#define LOGV(format, ...)
#endif

#endif
