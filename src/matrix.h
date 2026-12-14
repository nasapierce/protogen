// matrix.h
#ifndef MATRIX_H
#define MATRIX_H

#include <Adafruit_NeoPixel.h>

extern Adafruit_NeoPixel pixels;
extern uint32_t DEFAULTCOLOR;

// face structs
struct Nose {
    int current_nose;
    int keyframe;
    int last_time_animated;
    double animation_speed;
    bool booped;
};

struct Eyes {
    int current_eye;
    int keyframe;
    int last_time_animated;
    double animation_speed;
};

struct Maw {
    int current_maw;
    int keyframe;
    int last_time_animated;
    double animation_speed;
    bool speaking;
};

struct FaceType {
    std::vector<const int32_t*> assets;
    int keyframes;
    double animation_speed;
    bool animate;
};

struct MawType : FaceType {
    bool speaks;
};

extern struct Nose nose;
extern struct Eyes eyes;
extern struct Maw maw;
extern FaceType nose_dict[1];
extern FaceType eye_dict[13];
extern MawType maw_dict[1];

void drawFlipped(uint8_t width, uint8_t height, const int32_t *image, int32_t *flipped);
int getPixelIndex(uint8_t imageIndex, uint8_t totalWidth, uint8_t matrixWidth = 8, uint8_t matrixHeight = 8);
void clearNose();
void setNose( uint8_t nose_=0, uint8_t keyframe=0, bool update=true );
void clearEyes();
void setEyes( uint8_t eye_=0, uint8_t keyframe=0, bool update=true );
void clearMaw();
void setMaw( uint8_t maw_=0, uint8_t keyframe=0, bool update=true );
void animate();


#endif