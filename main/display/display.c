#include "display/display.h"
#include "font_emoji.h"
#include "lv_examples.h"

static lv_obj_t *scr = NULL;           // 屏幕对象

static lv_obj_t *fixed_label   = NULL; // 固定标签
static lv_obj_t *speak_label   = NULL; // 说话标签
static lv_obj_t *xiaozhi_label = NULL; // 小智标签
static lv_obj_t *llm_label     = NULL; // 表情标签
static lv_obj_t *qr_label      = NULL; // 二维码标签

static lv_color_t qr_bg_color;         // 二维码背景颜色
static lv_color_t qr_fg_color;         // 二维码前景颜色




// #define FIXED_TEXT "Hello,GY!\n你好,高扬!"



void display_init(void)
{
    bsp_lcd_init();
    scr = lv_scr_act();
}

void display_create_labels(display_label_e label)
{
    /* Task lock */
    lvgl_port_lock(0);

    switch (label)
    {
    case QR_LABLE:
        // qr_bg_color = lv_palette_lighten(LV_PALETTE_LIGHT_BLUE, 5);
        // qr_fg_color = lv_palette_darken(LV_PALETTE_BLUE, 4);
        if (qr_label == NULL)
        {
            qr_bg_color = lv_color_white();
            qr_fg_color = lv_color_black();
            qr_label    = lv_qrcode_create(lv_screen_active());
            lv_obj_align(qr_label, LV_ALIGN_CENTER, 0, -30);
            lv_qrcode_set_size(qr_label, 130);
            lv_qrcode_set_dark_color(qr_label, qr_fg_color);
            lv_qrcode_set_light_color(qr_label, qr_bg_color);
            /*Add a border[边框] with bg_color*/
            lv_obj_set_style_border_color(qr_label, qr_bg_color, 0);
            lv_obj_set_style_border_width(qr_label, 1, 0);
        }
        break;
    case LLM_LABLE:
        // llm
        if (llm_label == NULL)
        {
            llm_label = lv_label_create(scr);
            lv_obj_set_width(llm_label, LCD_H_RES);
            lv_obj_set_style_text_align(llm_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_align(llm_label, LV_ALIGN_CENTER, 0, -50);
            lv_obj_set_style_text_font(llm_label, font_emoji_64_init(), 0); // 设置字体
        }
        break;
    case XIAOZHI_LABLE:
        // xiaozhi
        if (xiaozhi_label == NULL)
        {
            xiaozhi_label = lv_label_create(scr);
            lv_obj_set_width(xiaozhi_label, LCD_H_RES - 30);
            lv_obj_set_style_text_align(xiaozhi_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_align(xiaozhi_label, LV_ALIGN_CENTER, 0, 40);
            lv_obj_set_style_text_font(xiaozhi_label, &font_puhui_16_4, 0); // 设置字体
        }
        break;
    case SPEAK_LABLE:
        // speak
        if (speak_label == NULL)
        {
            speak_label = lv_label_create(scr);
            lv_obj_set_width(speak_label, LCD_H_RES - 30);
            lv_obj_set_style_text_align(speak_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_align(speak_label, LV_ALIGN_CENTER, 0, -120);
            lv_obj_set_style_text_font(speak_label, &font_puhui_16_4, 0); // 设置字体
        }
        break;
    case FIXED_LABEL:
        // fixed label 创建
        if (fixed_label == NULL)
        {
            fixed_label = lv_label_create(scr);
            lv_obj_set_width(fixed_label, LCD_H_RES);
            lv_obj_set_style_text_align(fixed_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_align(fixed_label, LV_ALIGN_CENTER, 0, 120);
            lv_obj_set_style_text_font(fixed_label, &font_puhui_16_4, 0); // 设置字体
        }
        break;
    default:
        LOGE("不存在的label");
        break;
    }

    /* Task unlock */
    lvgl_port_unlock();
}

// ========================================================================================
char *emoji_mapping[42] = {
    "neutral",
    "😶",
    "happy",
    "🙂",
    "laughing",
    "😆",
    "funny",
    "😂",
    "sad",
    "😔",
    "angry",
    "😠",
    "crying",
    "😭",
    "loving",
    "😍",
    "embarrassed",
    "😳",
    "surprised",
    "😯",
    "shocked",
    "😱",
    "thinking",
    "🤔",
    "winking",
    "😉",
    "cool",
    "😎",
    "relaxed",
    "😌",
    "delicious",
    "🤤",
    "kissy",
    "😘",
    "confident",
    "😏",
    "sleepy",
    "😴",
    "silly",
    "😜",
    "confused",
    "🙄",
};

// ========================================================================================
void display_show_speakerText(char *text)
{
    /* Task lock */
    lvgl_port_lock(0);

    lv_label_set_text(speak_label, text);

    /* Task unlock */
    lvgl_port_unlock();
}

void display_show_xiaozhiText(char *text)
{
    /* Task lock */
    lvgl_port_lock(0);

    lv_label_set_text(xiaozhi_label, text);

    /* Task unlock */
    lvgl_port_unlock();
}

void display_show_emoji(char *emotion)
{
    char *emoji = "🙂";
    for (int i = 0; i < 42; i += 2)
    {
        if (strcmp(emotion, emoji_mapping[i]) == 0)
        {
            emoji = emoji_mapping[i + 1];
            break;
        }
    }

    /* Task lock */
    lvgl_port_lock(0);

    lv_label_set_text(llm_label, emoji);

    /* Task unlock */
    lvgl_port_unlock();
}

void display_show_QRcode(char *qr)
{
    /* Task lock */
    lvgl_port_lock(0);

    /*Set data*/
    lv_qrcode_update(qr_label, qr, strlen(qr));
    lv_obj_center(qr_label);

    /* Task unlock */
    lvgl_port_unlock();
}

void display_delete_QRcode(void)
{
    if (qr_label)
    {
        /* Task lock */
        lvgl_port_lock(0);

        lv_obj_del(qr_label);
        qr_label = NULL;

        /* Task unlock */
        lvgl_port_unlock();
    }
}


void display_show_fixedText(char *text)
{

    /* Task lock */
    lvgl_port_lock(0);

    /*显示文本*/
    lv_label_set_text(fixed_label, text);

    /* Task unlock */
    lvgl_port_unlock();
}
