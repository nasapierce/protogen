#ifndef PINS_H
#define PINS_H
 
#define SPIWIFI       SPI  // The SPI port
#define SPIWIFI_SS    2    // Chip select pin
#define ESP32_RESETN  4    // Reset pin
#define SPIWIFI_ACK   3    // a.k.a BUSY or READY pin
#define ESP32_GPIO0   -1   // None ?
#define MATRIX        0    // LED Matrix
#define TOUCH_PIN     1    // Touch Sensor
#define OLED_RESET    5    //
#define OLED_DC       6    //
#define OLED_CS       -1   //
/*
XIAO
D0  ==> LED MATRIX
D1  ==> TOUCH BUTTON
D2  ==> ESP32 D5
D3  ==> ESP32 D33
D4  ==> ESP32 EN
D5  ==> OLED RST
D6  ==> OLED DC

5V  ==> LED MATRIX / TOUCH BUTTON / ESP32 VIN
GND ==> LED MATRIX / TOUCH BUTTON / ESP32 GND
3V3 ==> 
D10 ==> ESP32 D14 / OLED MOSI
D9  ==> ESP32 D23
D8  ==> ESP32 D18 / OLED CLK
D7  ==> 
*/

#endif