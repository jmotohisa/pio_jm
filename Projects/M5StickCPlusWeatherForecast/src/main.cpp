/*

https://karakuri-musha.com/inside-technology/arduino-m5stickc-plus-09-adafruitgfx-weather_display/
https://gist.github.com/karakuri-musha/3feb61f238df241bb20a687f02527d50#file-02_display_owstatus_adaftuitgfx_for_m5stickcplus_hourly-ino

*/

#include <Arduino.h>

#include "SPI.h"                                                  // SPI通信制御ライブラリ
#include <WiFi.h>                                                 // Wifi制御用ライブラリ
#include <Preferences.h>                                          // 不揮発静メモリ制御ライブラリ
#include <time.h>                                                 // 時刻制御用ライブラリ

#include <M5StickCPlus.h>                                         // M5StickC 用ライブラリ

#include <Adafruit_GFX.h>                                         // 画面描画ライブラリ
#include <Adafruit_ST7789.h>                                      // ディスプレイ固有設定

#include <HTTPClient.h>                                           // Http制御クライアントライブラリ
#include <WiFiClientSecure.h>                                     // Https制御クライアントライブラリ

#include <ArduinoJson.h>                                          // JSONデータ制御用ライブラリ

#include "efont.h"                                                // Unicode表示用ライブラリ
#include "efontM5StickCPlus.h"                                    // Unicode表示用ライブラリ　
#include "efontEnableJa.h"                                        // Unicode表示用ライブラリ（日本語）

#include "Original_Icon_src.h"                                    // 自作アイコン画像定義ファイルの読み込み
                                                                  // ※この部分は皆さんで画像を作成してくださいね！

#include "mysetting.h"                                           // ユーザー設定ファイルの読み込み

// ESP32-PICO （M5StickCPlus） TFT接続GPIO
#define TFT_CS    5                                               // SPI(CS)通信用GPIO
#define TFT_DC    23                                              // SPI(DC)通信用GPIO
#define TFT_RST   18                                              // SPI(RST)通信用GPIO

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);   // ディスプレイ制御インスタンス生成

// ------------------------------------------------------------
// 定数/変数　定義部　Constant / variable definition section.
// ------------------------------------------------------------ 

// NTP接続情報　NTP connection information.
const char* NTPSRV          = "ntp.jst.mfeed.ad.jp";              // NTPサーバーアドレス NTP server address.
const long  GMT_OFFSET      = 9 * 3600;                           // GMT-TOKYO(時差９時間）9 hours time difference.
const int   DAYLIGHT_OFFSET = 0;                                  // サマータイム設定なし No daylight saving time setting

// 時刻・日付の生成　Time / date generation.
RTC_TimeTypeDef RTC_TimeStruct;                                   // RTC時刻　Times of Day.
RTC_DateTypeDef RTC_DateStruct;                                   // RTC日付  Date
int smin = 0;                                                     // 分単位の変更状況管理用
int shours = 0;                                                   // 時単位の変更状況管理用

// 色の定義 color definitions
const uint16_t  TFT_Color_BLACK        = 0x0000;                  // 黒
const uint16_t  TFT_Color_DARKGLEY     = 0x7BEF;                  // ダークグレイ
const uint16_t  TFT_Color_ORANGE       = 0xFDA0;                  // オレンジ
const uint16_t  TFT_Color_NAVY         = 0x000F;                  // ネイビー
const uint16_t  TFT_Color_BLUE         = 0x001F;                  // 青
const uint16_t  TFT_Color_GREENYELLOW  = 0xB7E0;                  // 黄緑
const uint16_t  TFT_Color_DARKGREEN    = 0x03E0;                  // ダークグリーン
const uint16_t  TFT_Color_GREEN        = 0x07E0;                  // 緑
const uint16_t  TFT_Color_PINK         = 0xFC9F;                  // ピンク
const uint16_t  TFT_Color_DARKCYAN     = 0x03EF;                  // ダークシアン
const uint16_t  TFT_Color_CYAN         = 0x07FF;                  // シアン
const uint16_t  TFT_Color_OLIVE        = 0x7BE0;                  // オリーブ
const uint16_t  TFT_Color_MAROON       = 0x7800;                  // マルーン
const uint16_t  TFT_Color_RED          = 0xF800;                  // 赤
const uint16_t  TFT_Color_YELLOW       = 0xFFE0;                  // 黄
const uint16_t  TFT_Color_PURPLE       = 0x780F;                  // 紫
const uint16_t  TFT_Color_MAGENTA      = 0xF81F;                  // マゼンタ
const uint16_t  TFT_Color_LIGHTGREY    = 0xC618;                  // ライトグレイ
const uint16_t  TFT_Color_WHITE        = 0xFFFF;                  // 白

// JSON用
const size_t mem_cap = 2048;                                      // JSON形式データ格納用メモリサイズ
StaticJsonDocument<mem_cap> n_jsondata;                           // JSON形式データ格納用

// 天気ステータス格納用
uint8_t Weather_Stats = 0;                                        // 0:初期化 1:雨 2:雪 3:注意 4:晴れ 5:曇り

// OpenWeatherへのhttpsクエリ生成用
const String sitehost = "api.openweathermap.org";                 // OpenWeatherのサイトホスト名
const String lang = "ja";                                         // 言語設定

// ========================================================================
// 各自で準備された設定に変更してください。　ここから↓
// ========================================================================
Preferences preferences;
//char ssid[33];                                                    // アクセスポイント情報（SSID）の格納用 
//char password[65];                                                // アクセスポイント情報（パスワード）の格納用
#define ssid MY_WIFI_SSID
#define password MY_WIFI_PW

// OpenWeatherへのhttpsクエリ生成用
const String Api_KEY  = ”Please correct it to the value that suits your environment.”;       // API-KEY（ユーザにより変わります。（皆さんで個別に入れましょう！））
char geo_lat[20] = MY_LAT_STR;                                     // 緯度（東京以外を指定する場合は編集してください）
char geo_lon[20] = MY_LON_STR;                                     // 経度（東京以外を指定する場合は編集してください）

// OpenWeatherのルート証明書を定義                                  // OpenWeatherのルート証明署を入力してください。（皆さんで個別に入れましょう！）
const char* ow_rootca = \                                         
"-----BEGIN CERTIFICATE-----\n" \
”Please correct it to the value that suits your environment.”
"-----END CERTIFICATE-----\n";

// ========================================================================
// 各自で準備された設定に変更してください。　ここまで↑
// ========================================================================



// ------------------------------------------------------------
// 関数　定義部　Function definition section.
// ------------------------------------------------------------ 
// ============================================================
// 時刻同期 関数　Time synchronization function.
// ============================================================
void time_sync(const char* ntpsrv, long gmt_offset, int daylight_offset) {
  
  // NTPサーバの時間とローカルの時刻を同期　Synchronize NTP server time to local time
  configTime(gmt_offset, daylight_offset, ntpsrv);                // NTPの設定

  // Get local time 
  struct tm timeInfo;                                             // tmオブジェクトをtimeinfoとして生成
  if (getLocalTime(&timeInfo)) {                                  // timeinfoに現在時刻を格納
    // 現在時刻の格納が正常終了したら実行
    Serial.print("NTP : ");                                       // シリアルモニターに表示
    Serial.println(ntpsrv);                                       // シリアルモニターに表示

    // 時刻の取り出し
    RTC_TimeTypeDef TimeStruct;                                   // 時刻格納用の構造体を生成
    TimeStruct.Hours   = timeInfo.tm_hour;                        // 時を格納
    TimeStruct.Minutes = timeInfo.tm_min;                         // 分を格納
    TimeStruct.Seconds = timeInfo.tm_sec;                         // 秒を格納
    M5.Rtc.SetTime(&TimeStruct);                                  // 時刻の書き込み

    RTC_DateTypeDef DateStruct;                                   // 日付格納用の構造体を生成
    DateStruct.WeekDay = timeInfo.tm_wday;                        // 曜日を格納
    DateStruct.Month = timeInfo.tm_mon + 1;                       // 月（0-11）を格納※1を足す
    DateStruct.Date = timeInfo.tm_mday;                           // 日を格納
    DateStruct.Year = timeInfo.tm_year + 1900;                    // 年を格納（1900年からの経過年を取得するので1900を足す）
    M5.Rtc.SetData(&DateStruct);                                  // 日付を書き込み

    Serial.printf("RTC %04d-%02d-%02d %02d:%02d:%02d\n",          // シリアルモニターに表示
    DateStruct.Year, DateStruct.Month, DateStruct.Date,
    TimeStruct.Hours, TimeStruct.Minutes, TimeStruct.Seconds);

  }
  else {
    Serial.print("NTP Sync Error ");                              // シリアルモニターに表示
  }
}

// ============================================================
// https要求実行 関数　
// ============================================================
bool Https_GetRes(String url_str,                                 // 引数１：要求（GET）実行先のURL（文字列）
                  String *payload) {                              // 引数２：要求結果の格納用
  
  if (WiFi.status() != WL_CONNECTED)                              // Wi-Fi接続の確認
    return false;                                                 // 未接続の場合Falseを戻す

  // OpenWeather に対して天気データを要求
  // https通信を行い、JSON形式データを取得する
  WiFiClientSecure *client = new WiFiClientSecure;                // インスタンス生成
  if(client) {
    client -> setCACert(ow_rootca);                               // ルート証明書のセット
    {
      HTTPClient https;                                           // HTTPClientのhttpsスコープブロックを追加

      Serial.print("[HTTPS] begin...\n");                         // シリアルモニタに出力
      if (https.begin(*client, url_str)) {                        // HTTPS要求セット
        Serial.print("[HTTPS] GET...\n");                         // シリアルモニタに出力
        int httpCode = https.GET();                               // HTTPS要求実行
  
        if (httpCode > 0) {                                       // 結果コードが0以上の場合
          Serial.printf("[HTTPS] GET... code: %d\n", httpCode);   // シリアルモニタに出力
  
          if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {  // 結果が正常出会った場合
            *payload = https.getString();                         // 要求結果を格納
            Serial.println(*payload);                             // シリアルモニタに出力
            return true;                                          // 関数の戻り値として「True]を返す
          }
        } else {                                                  // 結果がエラーであった場合
          Serial.printf("[HTTPS] GET... failed, error: %s\n", https.errorToString(httpCode).c_str()); // シリアルモニタにエラー出力 
          return false;                                           // 関数の戻り値として「False]を返す
        }
  
        https.end();                                              // HTTPS処理の終了
      } else {                                                    // 接続ができなかった場合
        Serial.printf("[HTTPS] Unable to connect\n");             // シリアルモニタにエラー出力
        return false;                                             // 関数の戻り値として「False」を返す
      }
    }
    delete client;                                                // インスタンスの削除
  } else {                                                        // インスタンスが正常に生成できなかった場合
    Serial.println("Unable to create client");                    // シリアルモニタにエラーを出力
    return false;                                                 // 関数の戻り値として「False」を返す
  }  
}

// ============================================================
// OpenWeatherデータ取得：描画 関数　
// ============================================================
void OpenWeather_get_print() {

  // 天気情報取得用URLの生成
  String url = "https://" + String(sitehost);                     // 要求先ホストの指定
  url += "/data/2.5/weather?";                                    // APIの指定
  url += "lat=" + String(geo_lat) + "&lon=" + String(geo_lon);    // 経度、緯度の指定
  url += "&units=metric&lang=" + lang;                            // 言語設定の指定
  url += "&appid=" + Api_KEY;                                     // APIキーの指定
  Serial.println(url);                                            // シリアルポート出力

  // 天気情報の取得とJSONデータからの値の取得
  String payload;                                                 // 取得データ格納用

  // OpenWeatherへのデータを要求が正常に行えた場合
  if (Https_GetRes(url, &payload)){                               
    DeserializationError error = deserializeJson(n_jsondata, payload); // JSONデータの格納
                                                                  
    if (error) {                                                  // JSONデータ格納に失敗した場合
      Serial.print(F("deserializeJson() failed: "));              // シリアルモニタに出力
      Serial.println(error.f_str());                              // シリアルモニタにエラーを出力
    } else {                                                      // 正常な場合はJSON形式データから値を取得して画面表示
                                                                            // JSON形式データから値の取得
        const int weather_id = n_jsondata["weather"][0]["id"];              // 天気IDの取得
        const String weather_str = n_jsondata["weather"][0]["description"]; // 天気概況の取得
        const double temp_v = n_jsondata["main"]["temp"];                   // 気温の取得
        const double temp_p = n_jsondata["main"]["pressure"];               // 気圧の取得
        const double temp_h = n_jsondata["main"]["humidity"];               // 湿度の取得
                                              
        String weather_v;                                                   // 天気格納用
        String temp_v_str = String(int(temp_v)) + "℃";                      // 温度を格納
        String temp_p_str = String(int(temp_p)) + "hPa";                    // 気圧を格納
        String himi_v_str = String(int(temp_h)) + "％";                      // 湿度を格納

        // 画面表示内容の生成
        if (weather_id >= 200 && weather_id < 600) {                        // 雨と判定
          weather_v = "雨";                                         
          Weather_Stats = 1;                                                // 天気ステータス設定
        }
        else if (weather_id >= 600 && weather_id < 700) {                   // 雪と判定
          weather_v = "雪";
          Weather_Stats = 2;                                                // 天気ステータス設定
        }
        else if (weather_id >= 700 && weather_id < 800) {                   // その他の天気と判定
          weather_v = weather_str;                                          // その他の天気概要の設定
          Weather_Stats = 3;                                                // 天気ステータス設定
        }
        else if (weather_id == 800) {                                        // 晴と判定
          weather_v = "晴れ";
          Weather_Stats = 4;                                                // 天気ステータス設定
        }
        else {                                                              // 曇りと判定
          weather_v = "曇り";
          Weather_Stats = 5;                                                // 天気ステータス設定
        }

        // 天気データ表示部分の更新用塗りつぶし
        tft.fillRect(129, 37, 111, 18, TFT_Color_BLACK);                    // 天気の描画範囲を塗りつぶし
        tft.fillRect(129, 37, 40, 55, TFT_Color_BLACK);                     // 天気の描画範囲を塗りつぶし
        tft.fillRect(205, 37, 35, 55, TFT_Color_BLACK);                     // 天気の描画範囲を塗りつぶし
        
        // 画面表示文字列の文字データへの変換と表示（efont)
        M5.Lcd.setTextColor(TFT_Color_WHITE, TFT_Color_BLACK);              // フォントカラーの指定
        char charBuf[100];                                                  // 文字列バッファの定義
        tft.setFont(&FreeSans9pt7b); 
        weather_v.toCharArray(charBuf, 100);                                // 天気の文字列変換
        printEfont(charBuf, 129, 41, 1);                                    // 天気の描画
        temp_v_str.toCharArray(charBuf, 100);                               // 気温の文字列変換
        printEfont(charBuf, 129, 59, 1);                                    // 気温の描画
        temp_p_str.toCharArray(charBuf, 100);                               // 気圧の文字列変換
        printEfont(charBuf, 129, 77, 1);                                    // 気圧の描画
        himi_v_str.toCharArray(charBuf, 100);                               // 湿度の文字列変換
        printEfont(charBuf, 205, 59, 1);                                    // 湿度の描画
     
    }
  }
  // OpenWeatherへのデータを要求が失敗した場合
  else {
    Serial.println("Connection failed (OpenWeather)");                      // シリアルモニタに出力
  }
}

// ============================================================
// 時計表示関数　Clock screen display function.
// ============================================================
void Clock_screen_display() {
  char buf[60];                                                   // 文字列データ生成用
  
  static const char *_wd[7] = {"Sun", "Mon", "Tue", "Wed", "Thr", "Fri", "Sat"}; // 曜日の定義　Definition of the day of the week.

  // 時刻・日付の取り出し　Extraction of time and date.
  M5.Rtc.GetTime(&RTC_TimeStruct);                                // 時間情報の取り出し　Get time information.
  M5.Rtc.GetData(&RTC_DateStruct);                                // 日付情報の取り出し　Get date information.

  // 画面書き換え処理　Screen rewriting process.
  if (smin == RTC_TimeStruct.Minutes) {                           // 分単位の変更がかかったかどうか確認
    tft.fillRect(82, 103, 35, 11, TFT_Color_BLACK);               // 「秒」だけが変わった場合、秒表示エリアだけ書き換え Rewrite only the display area of seconds.
  } else {
    tft.fillRect(3, 97, 90, 17, TFT_Color_BLACK);                 // 「分」が変わったら時刻全体を書き換え Rewrite the entire screen when the "minute" changes.
  }   

  if (shours != RTC_TimeStruct.Hours) {                          // 時単位の変更がかかったかどうか確認
    Serial.printf("Get OpenWeather json data %02d:%02d:%02d\n",  // シリアルモニターに表示
    RTC_TimeStruct.Hours, RTC_TimeStruct.Minutes, RTC_TimeStruct.Seconds);
    OpenWeather_get_print();                                     // 1時間に1回天気情報を取得する
  }
  
  tft.setTextColor(TFT_Color_GREEN);                              // 時刻表示色の設定
  
  // 数字・文字表示部分
  // 時刻表示
  tft.setCursor(3, 114);                                          // カーソル位置指定                 
  tft.setFont(&FreeSansBold12pt7b);                               // フォント指定
  tft.setTextSize(1);                                             // フォントサイズ指定
  sprintf(buf,"%02d:%02d", RTC_TimeStruct.Hours, RTC_TimeStruct.Minutes); // 文字列生成
  tft.print(buf);                                                 // 画面に文字列を描画
  
  // 日付表示
  tft.setCursor(81, 36);                                          // カーソル位置指定
  tft.setFont(&FreeSans24pt7b);                                   // フォント指定
  tft.setTextSize(1);                                             // フォントサイズ指定
  tft.setTextColor(TFT_Color_WHITE);                              // フォント色の指定
  sprintf(buf,"%02d/%02d", RTC_DateStruct.Month, RTC_DateStruct.Date);  // 文字列生成
  tft.print(buf);                                                 // 画面に文字列を描画

  // 曜日表示（En)
  tft.setCursor(200, 36);                                         // カーソル位置指定
  tft.setFont(&FreeSans9pt7b);                                    // フォント指定
  tft.setTextSize(1);                                             // フォントサイズ指定
  tft.setTextColor(TFT_Color_WHITE);                              // フォント色の指定
  sprintf(buf,"%s", _wd[RTC_DateStruct.WeekDay]);                 // 文字列生成
  tft.print(buf);                                                 // 画面に文字列を描画
 
  smin = RTC_TimeStruct.Minutes;                                  // 表示した「分」を保存
  shours = RTC_TimeStruct.Hours;                                  // 表示した「時」を保存

}


// ============================================================
// 起動時処理 関数　
// ============================================================
void setup() {
  // put your setup code here, to run once:
  M5.begin();                                                               // M5StickCPlusの初期化
  M5.Lcd.setRotation(1);                                                    // 画面の向きを指定（eFont用）
  
  // シリアルコンソールの開始　Start serial console.
  Serial.begin(115200);                                                     // シリアル通信の開始
  delay(500);                                                               // シリアル通信確保までの待機

  // initialise the display
  tft.init(135, 240);                                                       // 画面の初期化（AdaftuitGFX用）
  tft.setRotation(3);                                                       // 画面の向きを指定（AdafruitGFX用）
  tft.fillScreen(TFT_Color_BLACK);                                          // 画面全体を黒で塗りつぶし
  
  // Karakuri-Mushaロゴの描画
  tft.setCursor(30, 125);                                         // カーソル位置指定
  tft.setFont(&FreeSans9pt7b);                                    // フォント指定
  tft.setTextSize(1);                                             // フォントサイズ指定
  tft.setTextColor(TFT_Color_WHITE);                              // フォントカラー指定
  tft.print("@KATAKURI-MUSHA");                                   // ロゴ文字の表示
  tft.drawBitmap(80, 27, (uint8_t*)epd_bitmap_genroku_icon, 80, 80, TFT_Color_WHITE,TFT_Color_BLACK); // げんろく画像の描画

  
  // Wi-Fiアクセスポイント情報取得
  preferences.begin("AP-info", true);                             // 名前空間"AP-info"の指定と読み込みモード（true) 
  preferences.getString("ssid", ssid, sizeof(ssid));              // ssidの値を指定
  preferences.getString("pass", password, sizeof(password));      // passwordの値を指定 
  preferences.end();                                              // 処理終了
 
  // Wi-Fi接続 We start by connecting to a WiFi network           
  Serial.println();                                               // シリアルモニタに出力 
  Serial.println();                                               // シリアルモニタに出力
  Serial.print("Connecting to ");                                 // シリアルモニタに出力
  Serial.println(ssid);                                           // シリアルモニタに出力

  WiFi.begin(ssid, password);                                     // Wi-Fi接続開始
  
  while (WiFi.status() != WL_CONNECTED) {                         // Wi-Fi接続の状況を監視（WiFi.statusがWL_CONNECTEDになるまで繰り返し 
    delay(500); 
    Serial.print("."); } 
  
  // Wi-Fi接続結果をシリアルモニタへ出力 
  Serial.println("");                                             // シリアルモニタに出力
  Serial.println("WiFi connected");                               // シリアルモニタに出力
  Serial.println("IP address: ");                                 // シリアルモニタに出力
  Serial.println(WiFi.localIP());                                 // シリアルモニタに出力

  // 時刻同期関数
  time_sync(NTPSRV, GMT_OFFSET, DAYLIGHT_OFFSET);                 // 時刻同期関数の実行


  // 画面内の固定表示部分の描画
  tft.fillScreen(TFT_Color_BLACK);                                // 画面を黒で塗りつぶし
  tft.setCursor(30, 133);                                         // カーソル位置指定
  tft.setFont(&FreeSans9pt7b);                                    // フォント指定
  tft.setTextSize(1);                                             // フォントサイズ指定
  tft.setTextColor(TFT_Color_WHITE);                              // フォントカラー指定
  tft.print("@KATAKURI-MUSHA");                                   // ロゴ文字の表示

  tft.fillRect(3, 92, 236, 2, TFT_Color_RED);                     // 横線（TFT_Color_RED）１
  tft.fillRect(132, 96, 109, 2, TFT_Color_RED);                   // 横線（TFT_Color_RED）２
  tft.fillRect(148, 100, 93, 2, TFT_Color_RED);                   // 横線（TFT_Color_RED）３
  tft.fillRect(164, 104, 77, 2, TFT_Color_RED);                   // 横線（TFT_Color_RED）４
  tft.fillRect(180, 108, 61, 2, TFT_Color_RED);                   // 横線（TFT_Color_RED）５
  tft.fillRect(196, 112, 45, 2, TFT_Color_RED);                   // 横線（TFT_Color_RED）６

  // パラメータ名の記述
  M5.Lcd.setTextColor(TFT_Color_WHITE, TFT_Color_BLACK);          // フォントカラーの指定
  printEfont("天気:", 85, 41, 1);                                  // パラメータ名描画１
  printEfont("気温:", 85, 59, 1);                                  // パラメータ名描画２
  printEfont("気圧:", 85, 77, 1);                                  // パラメータ名描画３
  printEfont("湿度:", 167, 59, 1);                                 // パラメータ名描画３

  // OpenWeatherからのデータ取得と描画
  OpenWeather_get_print();                                        // OpenWeatherからのデータ取得描画関数の実行

}

// ============================================================
// 繰り返し処理 関数　
// ============================================================
void loop() {
  M5.update();                                                    // M5状態更新　M5 status update.
  Clock_screen_display();                                         // 時計表示　Clock display.
  delay(980);      

  /*
  // Wi-Fi接続の切断処理
  if (WiFi.status() == WL_CONNECTED) {                            // Wi-Fiからの切断
    Serial.println("Disconnect from WiFi");                       // シリアルモニタに出力
    WiFi.disconnect();                                            // Wi-Fi接続の切断
    while (WiFi.status() !=WL_DISCONNECTED) {                     // Wi-Fi接続の状況を監視（WiFi.statusがWL_DISCONNECTEDになるまで繰り返し
      delay(500);                                                 // 待機
      Serial.print(".");}                                         // シリアルモニタに出力
    Serial.println("");                                           // Wi-Fi切断結果をシリアルモニタへ出力
    Serial.println("WiFi disconnected");                          // Wi-Fi切断結果をシリアルモニタへ出力
  }
  */

  // 天気アイコンの表示処理（2つのアイコンを交互に表示することでアニメ化）
  switch (Weather_Stats) {                                        // Weather＿Statsの値によって表示するアイコンを変更
    case 1:
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Rain01, 80, 80, TFT_Color_BLUE,TFT_Color_BLACK);  // 雨：アイコン１描画
      delay(800);                                                                                 
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Rain02, 80, 80, TFT_Color_BLUE,TFT_Color_BLACK);  // 雨：アイコン２描画
      delay(800);                                                                                 
      break;
    case 2:
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Snow01, 80, 80, TFT_Color_WHITE,TFT_Color_BLACK);  // 雪：アイコン１描画
      delay(800);
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Snow02, 80, 80, TFT_Color_WHITE,TFT_Color_BLACK);  // 雪：アイコン２描画
      delay(800);
      break;
    case 3:
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Caut01, 80, 80, TFT_Color_YELLOW,TFT_Color_BLACK);  // 注意：アイコン１描画
      delay(800);
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Caut02, 80, 80, TFT_Color_YELLOW,TFT_Color_BLACK);  // 注意：アイコン２描画
      delay(800);
      break;
     case 4:
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Sun01, 80, 80, TFT_Color_ORANGE,TFT_Color_BLACK);  // 晴れ：アイコン１描画
      delay(800);
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Sun02, 80, 80, TFT_Color_ORANGE,TFT_Color_BLACK);  // 晴れ：アイコン２描画
      delay(800);
      break;
    case 5:
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Cloud01, 80, 80, TFT_Color_LIGHTGREY,TFT_Color_BLACK);  // 曇り：アイコン１描画
      delay(800);
      tft.drawBitmap(1, 8, (uint8_t*)epd_bitmap_Cloud02, 80, 80, TFT_Color_LIGHTGREY,TFT_Color_BLACK);  // 曇り：アイコン２描画
      delay(800);
      break;
  }
}