#ifndef _DISPLAY_H_
#define _DISPLAY_H_


#include "Com_config.h"
#include "Com_debug.h"
#include "bsp_lcd.h"

void display_init(void);


void display_create_labels(display_label_e label);

void display_show_speakerText(char *);
void display_show_xiaozhiText(char *);
void display_show_emoji(char *);
void display_show_QRcode(char *);
void display_show_fixedText(char *);

void display_delete_QRcode(void);

#endif // _DISPLAY_H_
