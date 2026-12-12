#include <Arduino.h>

// put function declarations here:
#include <M5Unified.h>
#include "M5UnitENV.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "mysetting.h"

const char* ssid     = MY_WIFI_SSID;
const char* password = MY_WIFI_PW;

// Open-Meteo API（札幌市北区付近の現在の海面気圧を取得・APIキー不要）
// const char* weather_url = "https://open-meteo.com";
float seaLevelhPa = 1013.25; // デフォルトの基準値
SHT3X sht30;
QMP6988 qmp6988;


// 最新の海面気圧を取得する関数
void updateSeaLevelPressure() {
  String weather_url = String("https://api.open-meteo.com/v1/forecast") +
                     "?latitude=" + String(MY_LAT_STR) +
                     "&longitude=" + String(MY_LON_STR) +
                     "&current=pressure_msl";

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(weather_url);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      JsonDocument doc; // ArduinoJson v7を使用
      if (!deserializeJson(doc, payload)) {
        seaLevelhPa = doc["current"]["pressure_msl"];
        Serial.printf("基準海面気圧を更新: %.2f hPa\n", seaLevelhPa);
      }
    }
    http.end();
  }
}

void setup() {
  M5.begin();
  // I2Cピンは機種やポートに合わせて適宜Wire.begin(sda, scl)を指定してください
  Wire.begin();
  Serial.begin(9600);

  M5.Display.setRotation(1);
  M5.Display.setTextSize(2);
//  M5.Display.setFont(&fonts::lgfxJapanGothic_16);
  if (!qmp6988.begin(&Wire, QMP6988_SLAVE_ADDRESS_L, 32, 33, 400000)) {
    M5.Display.println("QMP6988 begin failed");
    Serial.println("QMP6988 begin failed");
  }
  if (!sht30.begin(&Wire, SHT3X_I2C_ADDR, 32, 33, 400000)) {
    M5.Display.println("SHT30 begin failed");
    Serial.println("SHT30 begin failed");
  }
  // Wi-Fi接続
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi接続完了");

  // 起動時に最新の海面気圧を取得
  updateSeaLevelPressure();
  M5.Display.clear();
}

void loop() {
  M5.Display.setCursor(0, 0);
  // M5.Display.clear();

    if (sht30.update()) {
      Serial.println("-----SHT30-----");
      Serial.print("Temperature: ");
      Serial.print(sht30.cTemp);
      Serial.println(" degrees C");
      Serial.print("Humidity: ");
      Serial.print(sht30.humidity);
      Serial.println("% rH");
      Serial.println("-------------\r\n");
      M5.Display.printf("Temp: %.2f C\n", sht30.cTemp);
      M5.Display.printf("Hum : %.2f %%\n", sht30.humidity);
    }

    if (qmp6988.update()) {
      float p_hPa = qmp6988.pressure / 100.0;
      // 最新の海面気圧を基準にして高度(m)を計算
      float true_altitude = 44330.0 * (1.0 - pow(p_hPa / seaLevelhPa, 0.1903));

      Serial.printf("現地気圧: %.2f hPa / 補正後高度: %.1f m\n", p_hPa, true_altitude);
      Serial.println("-----QMP6988-----");
      Serial.print(F("Temperature: "));
      Serial.print(qmp6988.cTemp);
      Serial.println(" *C");
      Serial.print(F("Pressure: "));
      Serial.print(p_hPa);
      Serial.println(" hPa");
      Serial.print(F("Approx altitude: "));
      Serial.print(qmp6988.altitude);
      Serial.println(" m");
      Serial.print(F("True altidtude: "));
      Serial.print(true_altitude);
      Serial.println(" m");
      Serial.println("-------------\r\n");
      M5.Display.printf("Temp: %.2f C\n", qmp6988.cTemp);
      M5.Display.printf("Pres: %.2f hPa\n", p_hPa);
      M5.Display.printf("AltA: %.2f m\n",qmp6988.altitude);
      M5.Display.printf("AltT: %.2f m\n",true_altitude);
//      float pressure_hpa = qmp6988.calcPressure() / 100.0f;
      // M5.Display.printf("Pres: %.2f hPa\n", pressure_hpa);
    }
/*  
  if (sht30.update() == 0) {
    M5.Display.printf("Temp: %.2f C\n", sht30.cTemp);
    M5.Display.printf("Hum : %.2f %%\n", sht30.humidity);
  }

  float pressure_hpa = qmp6988.calcPressure() / 100.0f;
  M5.Display.printf("Pres: %.2f hPa\n", pressure_hpa);
*/
  delay(1000);
}