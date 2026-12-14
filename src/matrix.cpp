
#include "matrix.h"
#include "nose.h"
#include "eyes.h"
#include "maws.h"
#include "pins.h"
#include "oled.h"
#include <vector>

struct Nose nose = {
  .current_nose = 0,
  .keyframe = 0,
  .last_time_animated = -1,
  .animation_speed = 1,
  .booped = false
};

struct Eyes eyes = {
  .current_eye = 0,
  .keyframe = 0,
  .last_time_animated = -1,
  .animation_speed = 3
};

struct Maw maw = {
  .current_maw = 0,
  .keyframe = 0,
  .last_time_animated = -1,
  .animation_speed = 0.1,
  .speaking = false
};

FaceType nose_dict[1] = {
    { { nose_neutral }, 1, 1000, false }
};

FaceType eye_dict[13] = {
    { { eye_neutral }, 2, 3500, false },
    { { eye_heart_0, eye_heart_1, eye_heart_2 }, 3, 1000, true },
    { { eye_joy }, 2, 1000, false },
    { { eye_joyBlush }, 2, 1000, false },
    { { eye_boop, eye_boop, eye_dizzy_0, eye_dizzy_1, eye_dizzy_0, eye_dizzy_1, eye_dizzy_0, eye_dizzy_1, eye_annoyed, eye_annoyed, eye_annoyed_red, eye_annoyed_red, eye_annoyed_red }, 13, 1000, true },
    { { eye_questionMark }, 1, 1000, false },
    { { eye_flushed }, 2, 1000, false },
    { { eye_dizzy_0, eye_dizzy_1 }, 2, 1000, true },
    { { eye_exclamationPoint }, 1, 1000, false },
    { { eye_dead }, 1, 1000, false },
    { { eye_blushing }, 2, 1000, false },
    { { eye_annoyed }, 2, 1000, false },
    { { eye_angry }, 2, 1000, false }
};

MawType maw_dict[1] = {
    { { { maw_neutral_0, maw_neutral_1, maw_neutral_2, maw_neutral_3, maw_neutral_4, maw_neutral_3, maw_neutral_2, maw_neutral_1 }, 8, 200, true }, true }
};

Adafruit_NeoPixel pixels = Adafruit_NeoPixel(704, MATRIX, NEO_GRB + NEO_KHZ800);

// nasa : 255, 207, 102
uint32_t DEFAULTCOLOR = pixels.Color(255, 120, 0);

int32_t* drawFlipped(uint8_t width, uint8_t height, const int32_t *image) {
  int32_t* flipped = new int32_t[width * height];
  for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            // Source index from original
            int srcIndex = y * width + x;
            // Target index is mirrored within the row
            int destIndex = y * width + (width - 1 - x);
            
            // Read from PROGMEM if the original is stored there
            flipped[destIndex] = pgm_read_dword(&(image[srcIndex]));
        }
    }
    return flipped;
}

int getPixelIndex(uint8_t imageIndex, uint8_t totalWidth, uint8_t matrixWidth, uint8_t matrixHeight ) {
    // 1. Convert the flat image index into X and Y coordinates
    int x = imageIndex % totalWidth;
    int y = imageIndex / totalWidth;

    // 2. Determine which 8x8 matrix the pixel falls into
    int matrixID = x / matrixWidth;
    
    // 3. Find the local X inside that specific matrix
    int localX = x % matrixWidth;
    
    // 4. Calculate the index within that 8x8 block (local index)
    int localIndex = (y * matrixWidth) + localX;
    
    // 5. Add the offset (64 pixels per matrix) to get the final index
    int matrixOffset = matrixID * (matrixWidth * matrixHeight);
    
    return matrixOffset + localIndex;
}

void clearNose() {
    needsUpdate = true;
    for (int i = 128; i < 192; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
}

void setNose( uint8_t nose_, uint8_t keyframe, bool update ) {
    clearNose();
    if ( update ) {
        nose.current_nose = nose_;
        nose.keyframe = keyframe;
        nose.animation_speed = nose_dict[nose_].animation_speed;
    }
    for (int i = 128; i < 192; ++i) {
      int n = i - 128;
      uint32_t color = ( nose_dict[nose_].assets[keyframe][n] == 0x00ffffff ) ? DEFAULTCOLOR : pgm_read_dword(&(nose_dict[nose_].assets[keyframe][n]));
      pixels.setPixelColor( i, color );
    }
}

void clearEyes() {
    needsUpdate = true;
    for (int i = 0; i < 128; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
    for (int i = 192; i < 320; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
}

void setEyes( uint8_t eye_, uint8_t keyframe, bool update ) {
  clearEyes();
  if ( update ) {
      eyes.current_eye = eye_;
      eyes.keyframe = keyframe;
      eyes.animation_speed = eye_dict[eye_].animation_speed;
  }
  for (int i = 0; i < 128; ++i) {
    uint32_t color = ( eye_dict[eye_].assets[keyframe][i] == 0x00ffffff ) ? DEFAULTCOLOR : pgm_read_dword(&(eye_dict[eye_].assets[keyframe][i]));
    pixels.setPixelColor( getPixelIndex(i, 16), color );
  }
  
  int32_t* flipped = drawFlipped(16, 8, eye_dict[eye_].assets[keyframe]);
  for (int i = 192; i < 320; ++i) {
    int n = i - 192;
    uint32_t color = ( flipped[n] == 0x00ffffff ) ? DEFAULTCOLOR : pgm_read_dword(&(flipped[n]));
    pixels.setPixelColor( getPixelIndex(n, 16) + 192, color );
  }
}

void clearMaw() {
    needsUpdate = true;
    for (int i = 320; i < 704; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
}

void setMaw( uint8_t maw_, uint8_t keyframe, bool update ) {
  clearMaw();
  if ( update ) {
    maw.current_maw = maw_;
    maw.keyframe = keyframe;
    maw.animation_speed = maw_dict[maw_].animation_speed;
  }
  for (int i = 320; i < 512; ++i) {
      int n = i - 320;
      uint32_t color = ( maw_dict[maw_].assets[keyframe][n] == 0x00ffffff ) ? DEFAULTCOLOR : pgm_read_dword(&(maw_dict[maw_].assets[keyframe][n]));
      pixels.setPixelColor( getPixelIndex(n, 24) + 320, color );
  }

  int32_t* flipped = drawFlipped(24, 8, maw_dict[maw_].assets[keyframe]);
  for (int i = 512; i < 704; ++i) {
    int n = i - 512;
    uint32_t color = ( flipped[n] == 0x00ffffff ) ? DEFAULTCOLOR : pgm_read_dword(&(flipped[n]));
    pixels.setPixelColor( getPixelIndex(n, 24) + 512, color );
  }
}

void animate() {
  unsigned long now = millis();
  // breathe
  if ( now >= nose.last_time_animated + nose.animation_speed && nose_dict[nose.current_nose].animate ) {
    if ( nose.keyframe + 1 < nose_dict[nose.current_nose].keyframes ) {
      nose.keyframe++;
    } else {
      nose.keyframe = 0;
    }
    nose.last_time_animated = now;
  }
  setNose( nose.current_nose, nose.keyframe );
  // blink
  /*if ( now >= eyes.last_time_animated + eyes.animation_speed && !eye_dict[eyes.current_eye].animate && !nose.booped ) {
    if ( eyes.keyframe + 1 < eye_dict[eyes.current_eye].keyframes ) {
      eyes.keyframe++;
      eyes.animation_speed = 250;
      clearEyes();
    } else {
      eyes.keyframe = 0;
      setEyes( eyes.current_eye, eyes.keyframe );
    }
    eyes.last_time_animated = now;
  }*/
  // eyes
  if ( now >= eyes.last_time_animated + eyes.animation_speed && eye_dict[eyes.current_eye].animate ) {
    if ( eyes.keyframe + 1 < eye_dict[eyes.current_eye].keyframes ) {
      eyes.keyframe++;
    } else {
      eyes.keyframe = 0;
    }
    setEyes( eyes.current_eye, eyes.keyframe );
    eyes.last_time_animated = now;
  }
  // maw
  if ( now >= maw.last_time_animated + maw.animation_speed && maw_dict[maw.current_maw].animate && !maw_dict[maw.current_maw].speaks ) {
    if ( maw.keyframe + 1 < maw_dict[maw.current_maw].keyframes ) {
      maw.keyframe++;
    } else {
      maw.keyframe = 0;
    }
    setMaw( maw.current_maw, maw.keyframe );
    maw.last_time_animated = now;
  }
  // animate maw when speaking
  if ( now >= maw.last_time_animated + maw.animation_speed && maw_dict[maw.current_maw].animate && maw_dict[maw.current_maw].speaks && maw.speaking ) {
    if ( maw.keyframe + 1 < maw_dict[maw.current_maw].keyframes ) {
      maw.keyframe++;
    } else {
      maw.keyframe = 0;
    }
    setMaw( maw.current_maw, maw.keyframe );
    maw.last_time_animated = now;
  }
  // reset back to frame 0 when not speaking
  if ( now >= maw.last_time_animated + maw.animation_speed && maw_dict[maw.current_maw].animate && maw_dict[maw.current_maw].speaks && !maw.speaking ) {
    maw.keyframe = 0;
    setMaw( maw.current_maw, maw.keyframe );
    maw.last_time_animated = now;
  }
}
