#include <Arduino.h>
#include <M5Atom.h>
#include <FastLED.h>

#define NUM_LEDS 1
#define DATA_PIN 27

CRGB leds[NUM_LEDS];
CRGB dispColor(uint8_t r, uint8_t g, uint8_t b) {
  return (CRGB)((r << 16) | (g << 8) | b);
}

void setLed(CRGB color) {
  leds[0] = color;
  FastLED.show();
}

void setup() {
  M5.begin(true,false,true);
  // pinMode(DATA_PIN,OUTPUT);
//  M5.Led.setAutoDisplay(false);
  Serial.begin(115200);
  Serial.println("serial initialized");
  FastLED.addLeds<SK6812, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(20); // 輝度設定（0〜255）
}

void loop() {
  M5.update();

  if (M5.Btn.wasPressed()) {
    leds[0] = CRGB::Blue;
    FastLED.show();
    delay(1000);
  } else {
    leds[0] = CRGB::Red;
    FastLED.show();
  }

  delay(100);
  setLed(CRGB::Black);
  delay(100);
}

