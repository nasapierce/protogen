#ifndef OLED_H
#define OLED_H

#include <U8g2lib.h>

extern U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI oled;
extern bool needsUpdate;

void initializeOLED();
void drawFace();
void drawScreen();

#endif