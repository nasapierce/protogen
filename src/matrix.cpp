
#include "matrix.h"
#include "nose.h"
#include "eyes.h"
#include "maws.h"
#include "pins.h"
#include <vector>

struct FaceType {
    std::vector<const unsigned long*> assets;
    int keyframes;
    double animation_speed;
    bool animate;
};

FaceType nose_dict[] = {
    { { nose_neutral }, 1, 1000, false }
};

FaceType eye_dict[] = {
    { { eye_neutral }, 2, 3500, false },
    { { eye_heart_0, eye_heart_1, eye_heart_2 }, 3, 1000, true },
    { { eye_joy }, 2, 1000, false },
    { { eye_joyBlush }, 2, 1000, false },
    { { eye_boop }, 1, 1000, false },
    { { eye_questionMark }, 1, 1000, false },
    { { eye_flushed }, 2, 1000, false },
    { { eye_dizzy_0, eye_dizzy_1 }, 2, 1000, true },
    { { eye_exclamationPoint }, 1, 1000, false },
    { { eye_dead }, 1, 1000, false },
    { { eye_blushing }, 2, 1000, false },
    { { eye_annoyed }, 2, 1000, false },
    { { eye_angry }, 2, 1000, false }
};

FaceType maw_dict[] = {
    { { maw_neutral_0, maw_neutral_1, maw_neutral_2, maw_neutral_3, maw_neutral_4, maw_neutral_3, maw_neutral_2, maw_neutral_1 }, 
        8, 100, true }
};

Adafruit_NeoPixel pixels = Adafruit_NeoPixel(704, MATRIX, NEO_GRB + NEO_KHZ800);

// nasa : 255, 207, 102
uint32_t DEFAULTCOLOR = pixels.Color(255, 120, 0);

unsigned long* drawFlipped(int width, int height, const unsigned long * image) {
  unsigned long* flipped = new unsigned long[width * height];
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

int getPixelIndex(int imageIndex, int totalWidth, int matrixWidth, int matrixHeight ) {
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
    for (int i = 128; i < 192; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
}

void setNose( int nose_, int keyframe, bool update ) {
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
    for (int i = 0; i < 128; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
    for (int i = 192; i < 320; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
}

void setEyes( int eye_, int keyframe, bool update ) {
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
  
  unsigned long* flipped = drawFlipped(16, 8, eye_dict[eye_].assets[keyframe]);
  for (int i = 192; i < 320; ++i) {
    int n = i - 192;
    uint32_t color = ( flipped[n] == 0x00ffffff ) ? DEFAULTCOLOR : pgm_read_dword(&(flipped[n]));
    pixels.setPixelColor( getPixelIndex(n, 16) + 192, color );
  }
}

void clearMaw() {
    for (int i = 320; i < 704; ++i) {
        pixels.setPixelColor( i, pixels.Color(0, 0, 0));
    }
}

void setMaw( int maw_, int keyframe, bool update ) {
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

  unsigned long* flipped = drawFlipped(24, 8, maw_dict[maw_].assets[keyframe]);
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
    setNose( nose.current_nose, nose.keyframe );
    nose.last_time_animated = now;
  }
  // blink
  if ( now >= eyes.last_time_animated + eyes.animation_speed && !eye_dict[eyes.current_eye].animate && !nose.booped ) {
    if ( eyes.keyframe + 1 < eye_dict[eyes.current_eye].keyframes ) {
      eyes.keyframe++;
      eyes.animation_speed = 250;
      clearEyes();
    } else {
      eyes.keyframe = 0;
      setEyes( eyes.current_eye, eyes.keyframe );
    }
    eyes.last_time_animated = now;
  }
  // eyes
  if ( now >= eyes.last_time_animated + eyes.animation_speed && eye_dict[eyes.current_eye].animate && !nose.booped ) {
    if ( eyes.keyframe + 1 < eye_dict[eyes.current_eye].keyframes ) {
      eyes.keyframe++;
    } else {
      eyes.keyframe = 0;
    }
    setEyes( eyes.current_eye, eyes.keyframe );
    eyes.last_time_animated = now;
  }
/*
  // speaking
  if ( now >= maw.last_time_animated + maw.animation_speed && maw_dict[maw.current_maw].animate && maw.speaking ) {
    if ( maw.keyframe + 1 < maw_dict[maw.current_maw].keyframes ) {
      maw.keyframe++;
    } else {
      maw.keyframe = 0;
    }
    setMaw( maw.current_maw, maw.keyframe );
    maw.last_time_animated = now;
  }
  if ( now >= maw.last_time_animated + maw.animation_speed && maw_dict[maw.current_maw].animate && !maw.speaking ) {
    maw.keyframe = 0;
    setMaw( maw.current_maw, maw.keyframe );
    maw.last_time_animated = now;
  }
  // maw
  if ( now >= maw.last_time_animated + maw.animation_speed && !maw_dict[maw.current_maw].animate ) {
    if ( maw.keyframe + 1 < maw_dict[maw.current_maw].keyframes ) {
      maw.keyframe++;
    } else {
      maw.keyframe = 0;
    }
    setMaw( maw.current_maw, maw.keyframe );
    maw.last_time_animated = now;
  }
*/
}
