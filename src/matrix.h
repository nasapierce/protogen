// matrix.h
#ifndef MATRIX_H
#define MATRIX_H

#include <Adafruit_NeoPixel.h>

extern Adafruit_NeoPixel pixels;
extern uint32_t DEFAULTCOLOR;

// face structs
struct {
    int current_nose = 0;
    int keyframe = 0;
    int last_time_animated = -1;
    double animation_speed = 1;
    bool booped = false;
} nose;

struct {
    int current_eye = 0;
    int keyframe = 0;
    int last_time_animated = -1;
    double animation_speed = 3;
} eyes;

struct {
    int current_maw = 0;
    int keyframe = 0;
    int last_time_animated = -1;
    double animation_speed = 0.1;
    bool speaking = false;
} maw;

unsigned long* drawFlipped(int width, int height, const unsigned long * image);
int getPixelIndex(int imageIndex, int totalWidth, int matrixWidth = 8, int matrixHeight = 8);
void clearNose();
void setNose( int nose_=0, int keyframe=0, bool update=true );
void clearEyes();
void setEyes( int eye_=0, int keyframe=0, bool update=true );
void clearMaw();
void setMaw( int maw_=0, int keyframe=0, bool update=true );
void animate();

#endif