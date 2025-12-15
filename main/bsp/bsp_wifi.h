#ifndef _BSP_WIFI_H_
#define _BSP_WIFI_H_

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <nvs_flash.h>
#include "esp_log.h"
#include "qrcode.h"
#include "Com_config.h"
#include "Com_debug.h"
typedef void(* Wifi_Cb)(void);

void bsp_wifi_init(void);

void bsp_wifi_start(Wifi_Cb cb);

#endif // _BSP_WIFI_H_
