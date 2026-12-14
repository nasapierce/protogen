/*
  Protogen
 */

#include "pins.h"
#include "matrix.h"
#include "config.h"
#include "oled.h"

// setup
void setup() {
  Serial.begin(9600);
  while (!Serial) {
    ; // wait for serial port to connect. Needed for native USB port only
  }
  Serial.println("Started");

  initializeOLED();

  pixels.begin();
  pixels.setBrightness(255 * BRIGHTNESS);
  pixels.clear();
  pixels.show();

  setEyes( 0, 0 );
  setNose( 0, 0 );
  setMaw( 0, 0 );

  pinMode(TOUCH_PIN, INPUT);
}

void printMemoryUsage() {
  // Internal Heap (SRAM)
  uint32_t totalHeap = ESP.getHeapSize();
  uint32_t freeHeap = ESP.getFreeHeap();
  uint32_t usedHeap = totalHeap - freeHeap;
  uint32_t minFreeHeap = ESP.getMinFreeHeap(); // Lowest point since boot

  Serial.printf("Heap: %u / %u bytes used (%.1f%%)\n", 
                usedHeap, totalHeap, (usedHeap * 100.0) / totalHeap);
  Serial.printf("Min Free Heap Ever: %u bytes\n", minFreeHeap);
  Serial.printf("Largest Free Block: %u bytes\n", ESP.getMaxAllocHeap());

  // External PSRAM (if available on your board)
  if (psramFound()) {
    uint32_t totalPsram = ESP.getPsramSize();
    uint32_t freePsram = ESP.getFreePsram();
    Serial.printf("PSRAM: %u / %u bytes used\n", totalPsram - freePsram, totalPsram);
  }
}

// loop
void loop() {
  printMemoryUsage();
  if ( digitalRead(TOUCH_PIN) == HIGH && nose.booped == false ) {
    setEyes(4, 0); // change to booped eyes but do not update the eyes
    nose.booped = true;
  }
  if ( digitalRead(TOUCH_PIN) == LOW && nose.booped == true ) {
    setEyes(0, 0);
    nose.booped = false;
  }

  unsigned long startMillis = millis();
  int signalMin = 4095;
  int signalMax = 0;

  while (millis() - startMillis < SAMPLE_WINDOW_MS) {
    int sample = analogRead(MIC_PIN);
    if (sample < signalMin) signalMin = sample;
    if (sample > signalMax) signalMax = sample;
  }

  int peakToPeak = signalMax - signalMin;
  maw.speaking = peakToPeak > 2000;

  animate();
  pixels.show();
  // if (needsUpdate) drawScreen();
}
