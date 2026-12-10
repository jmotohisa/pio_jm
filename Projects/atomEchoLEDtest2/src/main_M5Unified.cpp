//#include <Arduino.h>
/*
#include <M5Unified.h>
#include <FastLED.h>

#define NUM_LEDS 1
#define DATA_PIN 27

CRGB leds[NUM_LEDS];
CRGB dispColor(uint8_t r, uint8_t g, uint8_t b) {
  return (CRGB)((r << 16) | (g << 8) | b);
}

void setLed(CRGB color) {
  // change RGB to GRB
  uint8_t t = color.r;
  color.r = color.g;
  color.g = t;
  leds[0] = color;
  FastLED.show();
}

void setup() {
  auto cfg=M5.config();
  M5.begin(cfg);
  pinMode(DATA_PIN,OUTPUT);
  M5.Led.setAutoDisplay(false);
  FastLED.addLeds<SK6812, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(20); // 輝度設定（0〜255）
}

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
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
*/