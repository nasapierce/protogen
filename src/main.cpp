/*
  Protogen
 */

 // Libraries
#include <Adafruit_NeoPixel.h>
#include <SPI.h>
#include <WiFiNINA.h>
#include <string>
#include <vector>
#include <PDM.h>
#include <U8g2lib.h>

// custom definitions
#include "pins.h"
#include "secrets.h"
#include "nose.h"
#include "eyes.h"
#include "maws.h"
#include "config.h"

// WiFi variables
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
int keyIndex = 0;

int led =  LED_BUILTIN;
int status = WL_IDLE_STATUS;
WiFiServer server(80);

short sampleBuffer[256];
volatile int samplesRead;

PDMClass mic(PIN_PDM_DIN, PIN_PDM_CLK, PIN_PDM_PWR);

U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI oled(U8G2_R0, OLED_CS, OLED_DC, OLED_RESET);

Adafruit_NeoPixel pixels = Adafruit_NeoPixel(704, MATRIX, NEO_GRB + NEO_KHZ800);

// nasa : 255, 207, 102
uint32_t DEFAULTCOLOR = pixels.Color(255, 120, 0);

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

int getPixelIndex(int imageIndex, int totalWidth, int matrixWidth = 8, int matrixHeight = 8) {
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

void setNose( int nose_=0, int keyframe=0, bool update=true ) {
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

void setEyes( int eye_=0, int keyframe=0, bool update=true ) {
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

void setMaw( int maw_=0, int keyframe=0, bool update=true ) {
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

void onPDMdata() {
  int bytesAvailable = PDM.available();
  PDM.read(sampleBuffer, bytesAvailable);
  samplesRead = bytesAvailable / 2;
}

// printWiFiStatus
void printWiFiStatus() {
  // print the SSID of the network you're attached to:
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  // print your WiFi shield's IP address:
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  // print where to go in a browser:
  Serial.print("To see this page in action, open a browser to http://");
  Serial.println(ip);

}

// setup
void setup() {
  Serial.begin(9600);
  while (!Serial) {
    ; // wait for serial port to connect. Needed for native USB port only
  }

  Serial.println("Started");

  PDM.onReceive(onPDMdata);
  if (!PDM.begin(0, 16000)) { // Start PDM
    Serial.println("Failed to start PDM!");
    while (1);
  } else {
    Serial.println("PDM started Successfully!");
  }

/*oled.begin();
  oled.clearBuffer();        
  oled.setFont(u8g2_font_ncenB14_tr);  
  oled.drawStr(0, 24, "Hello"); 
  oled.sendBuffer(); */

  pixels.begin();
  pixels.setBrightness(255 * BRIGHTNESS);
  pixels.clear();
  pixels.show();

  pinMode(led, OUTPUT);      // set the LED pin mode
  pinMode(TOUCH_PIN, INPUT);
/*
  Serial.println("Access Point Web Server");

  // Set up the pins!
  WiFi.setPins(SPIWIFI_SS, SPIWIFI_ACK, ESP32_RESETN, ESP32_GPIO0, &SPIWIFI);

  // check for the WiFi module:
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    // don't continue
    while (true);
  }

  String fv = WiFi.firmwareVersion();
  if (fv < "1.0.0") {
    Serial.println("Please upgrade the firmware");
  }

  // print the network name (SSID);
  Serial.print("Creating access point named: ");
  Serial.println(ssid);

  // Create open network. Change this line if you want to create an WEP network:
  status = WiFi.beginAP(ssid, pass);
  //if (status != WL_AP_LISTENING) {
  //  Serial.println("Creating access point failed");
    // don't continue
  //  while (true);
  //}

  // wait 10 seconds for connection:
  delay(10000);

  // start the web server on port 80
  server.begin();

  // you're connected now, so print out the status
  printWiFiStatus();
*/
}

// loop
void loop() {
  if ( samplesRead ) {
    int maxVal = 0;
    for ( int i = 0; i < samplesRead; i++ ) {
      maxVal = max( maxVal, abs(sampleBuffer[i]) );
    }
    if ( maxVal > THREASHOLD ) {
      Serial.println("ACTIVE");
    } else {
      Serial.println("SILENT");
    }
    samplesRead = 0;
  }
  if ( digitalRead(TOUCH_PIN) == HIGH && nose.booped == false ) {
    setEyes(4, 0, false);
    nose.booped = true;
  }
  if ( digitalRead(TOUCH_PIN) == LOW && nose.booped == true ) {
    setEyes(eyes.current_eye, eyes.keyframe);
    nose.booped = false;
  }

  // animate();

  // pixels.show();

  // compare the previous status to the current status
  /*
  if (status != WiFi.status()) {
    // it has changed update the variable
    status = WiFi.status();

    if (status == WL_AP_CONNECTED) {
      // a device has connected to the AP
      Serial.println("Device connected to AP");
    } else {
      // a device has disconnected from the AP, and we are back in listening mode
      Serial.println("Device disconnected from AP");
    }
  }
  
  WiFiClient client = server.available();   // listen for incoming clients

  if (client) {                             // if you get a client,
    Serial.println("new client");           // print a message out the serial port
    String currentLine = "";                // make a String to hold incoming data from the client
    while (client.connected()) {            // loop while the client's connected
      if (client.available()) {             // if there's bytes to read from the client,
        char c = client.read();             // read a byte, then
        Serial.write(c);                    // print it out the serial monitor
        if (c == '\n') {                    // if the byte is a newline character

          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();

            // the content of the HTTP response follows the header:
            client.print("Click <a href=\"/H\">here</a> turn the LED on<br>");
            client.print("Click <a href=\"/L\">here</a> turn the LED off<br>");

            // The HTTP response ends with another blank line:
            client.println();
            // break out of the while loop:
            break;
          }
          else {      // if you got a newline, then clear currentLine:
            currentLine = "";
          }
        }
        else if (c != '\r') {    // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }

        // Check to see if the client request was "GET /H" or "GET /L":
        if (currentLine.endsWith("GET /H")) {
          digitalWrite(led, HIGH);               // GET /H turns the LED on
        }
        if (currentLine.endsWith("GET /L")) {
          digitalWrite(led, LOW);                // GET /L turns the LED off
        }
      }
    }
    // close the connection:
    client.stop();
    Serial.println("client disconnected");
  } */
}
