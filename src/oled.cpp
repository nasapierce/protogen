#include "oled.h"
#include "pins.h"
#include "matrix.h"

U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI oled = U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI(U8G2_R0, OLED_CS, OLED_DC, OLED_RESET);
bool needsUpdate = true;

void initializeOLED() {
    oled.begin(); // U8G2 initialize
}

void drawARGB(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const int32_t *bitmap) {
    uint8_t xbm[w] = {0};
    for(uint8_t row = 0; row < w; row++) {
        for(uint8_t col = 0; col < h; col++) {
            uint32_t pixel = pgm_read_dword(&bitmap[row * h + col]);
            if((pixel & 0x00FFFFFF) != 0) {
                xbm[row] |= (1 << col);
            }
        }
    }
    oled.drawXBM(x, y, w, h, xbm);
}

void drawFace() {
    // eyes
    drawARGB(0, 0, 16, 8, eye_dict[eyes.current_eye].assets[eyes.keyframe]);
    int32_t flippedEye[128];
    drawFlipped(16, 8, eye_dict[eyes.current_eye].assets[eyes.keyframe], flippedEye);
    drawARGB(32, 0, 16, 8, flippedEye);
    // nose
    drawARGB(20, 4, 8, 8, nose_dict[nose.current_nose].assets[nose.keyframe]);
    // maw
    drawARGB(0, 9, 24, 8, maw_dict[maw.current_maw].assets[maw.keyframe]);
    int32_t flippedMaw[192];
    drawFlipped(24, 8, maw_dict[maw.current_maw].assets[maw.keyframe], flippedMaw);
    drawARGB(26, 9, 24, 8, flippedMaw);
}

void drawScreen() {
    oled.clearBuffer();
    drawFace();
    oled.sendBuffer();
    //oled.updateDisplayArea(0, 0, 1, 1);
    needsUpdate = false;
}