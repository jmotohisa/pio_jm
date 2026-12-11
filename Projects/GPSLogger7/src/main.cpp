// GPS Logger7 version 0.2a

#define PROGRAM "GPSlogger7"
#define VERSION "0.2a"

/*
  GPS Logger for STM32F103C8 (Blue Pill)
  This program logs GPS data to an SD card and displays information on an OLED screen.

  Hardware connections:

• SSD1306（I2C接続）
	• SCL: PB6
	• SDA: PB7
• SDカード（SPI1接続）
	• SCK: PA5
	• MISO: PA6
	• MOSI: PA7
	• CS: PA4（コード側で任意のGPIOに変更可能）
• M96BPL（I2C)

*/

#define USE_TINYGPS

// uncomment if use STM32F103 (blue pill) with STM32duino bootoloader
#define STM32duino

// uncomment if debug and use serial
//#define DEBUG_SERIAL

// uncomment if flush timer enable
// #define FLUSH_TIMER_ENABLE

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SdFat.h>
#include <SSD1306Ascii.h>
#include <SSD1306AsciiWire.h>

#ifdef USE_TINYGPS
  #include <TinyGPS++.h>
  TinyGPSPlus tinyGps;
#endif

#ifdef FLUSH_TIMER_ENABLE
  #ifndef STM32duino
    #include <MsTimer2.h>
  #endif
#endif

#ifndef STM32duino
#define LED_PIN_NO 7
#define SW_PIN_NO 6
#define LED_ON HIGH
#define LED_OFF LOW
#define SD_CHIP_SELECT 10
#else
#define LED_PIN_NO PC13
#define SW_PIN_NO PB5
#define LED_ON LOW
#define LED_OFF HIGH
#define SD_CHIP_SELECT PA4
#endif

#define TimeZone (9)
#define logPeriod 5000

#define BUFSIZE 120
#define BUF2SIZE 12

// initialize the library with the numbers of the interface pins
// HardwareSerial SerialGPS(PA3, PA2);
#ifdef STM32duino
#define GPSRaw Serial2
#else
#define GPSRaw Serail1
#endif

// setup u8g object
// 0X3C+SA0 - 0x3C or 0x3D
#define I2C_ADDRESS 0x3C

// Define proper RST_PIN if required.
#define RST_PIN -1

SSD1306AsciiWire oled;
SdFat SD;

#ifdef FLUSH_TIMER_ENABLE
  #ifdef STM32duino
    HardwareTimer *MyTim = new HardwareTimer(TIM2);
  #else
    #include <MsTimer2.h>
  #endif
#endif

File logFile;

uint8_t gpsHour, gpsMin, gpsSec;
uint16_t gpsYear;
uint8_t gpsDay, gpsMonth;

char strbuf[BUFSIZE];
char strbuf2[BUFSIZE];
char s1[BUF2SIZE];
char filename[14];
char utcTime[11];
char utcDate[7];
char statGPS[2];
char latitude[11];
char NS[2];
char longtude[12];
char WE[2];
bool fileEnable;
bool runMode;
bool logFileOpened;
bool isGPSValidDetedcted=false;

// Prototypes
void doLogging();
void recvStr();
int strip_NMEA(char *orig, int offset, int count);
bool checkSDFile();
void send_nmea_command(const char *p);
void send_PUBX_packet(const char *p);
void dateTime(uint16_t* date, uint16_t* time);
void gpsTime(const char *utcTime);
void gpsDate(const char *utcDate);
void UTCtoLT();
int mysubstr(char *t, const char *s, int pos, unsigned int len );
bool setFileName();
void flushSD();
void log_to_file();
static void smartDelay(unsigned long ms);
void configure_GP8013T();

void setup() {
  int offset;
#ifdef DEBUG_SERIAL
  #ifdef STM32duino
  Serial.begin(115200);
  #else
  Serial.begin(9600);
  #endif
  delay(1000);
  Serial.println("%S version: %s",PROGRAM,VERSION);
  Serial.println("GPS Logger Started.");
#endif

  pinMode(LED_PIN_NO, OUTPUT) ;      // LEDに接続
  pinMode(SW_PIN_NO, INPUT_PULLUP ) ; // SW に接続し内部プルアップに設定

  // initialize OLED Display M096P4BL
  Wire.begin();
  Wire.setClock(400000L);
#if RST_PIN >= 0
  oled.begin(&Adafruit128x64, I2C_ADDRESS, RST_PIN);
#else // RST_PIN >= 0
  oled.begin(&Adafruit128x64, I2C_ADDRESS);
#endif // RST_PIN >= 0
  // Call oled.setI2cClock(frequency) to change from the default frequency.

  oled.setFont(X11fixed7x14);
//  oled.setFont(System5x7);
  oled.clear();
  oled.setCursor(0,0);

  // initialize Hardware Serial and GPS
  GPSRaw.begin(9600);
  while(!GPSRaw);
  delay(1000);

  oled.print("GPS ready");
#ifdef DEBUG_SERIAL
  #ifdef USE_TINYGPS
  Serial.println("GPS ready");
  Serial.println(F("Sats HDOP  Latitude   Longitude   Fix  Date       Time     Date Alt    Course Speed Card  Distance Course Card  Chars Sentences Checksum"));
  Serial.println(F("           (deg)      (deg)       Age                      Age  (m)    --- from GPS ----  ---- to London  ----  RX    RX        Fail"));
  Serial.println(F("----------------------------------------------------------------------------------------------------------------------------------------"));
  #else
  Serial.println("GPS ready");
  #endif
#endif

  // wait until GPSdata becomes valid
#ifdef USE_TINYGPS
  do {
    delay(500);
    oled.setCursor(0,0);
    oled.print("Waiting Valid data");
    #ifdef DEBUG_SERIAL
    Serial.println("Waiting for valid location and date data.");
    printInt(tinyGps.satellites.value(), tinyGps.satellites.isValid(), 5);
    printFloat(tinyGps.hdop.hdop(), tinyGps.hdop.isValid(), 6, 1);
    printFloat(tinyGps.location.lat(), tinyGps.location.isValid(), 11, 6);
    printFloat(tinyGps.location.lng(), tinyGps.location.isValid(), 12, 6);
    printInt(tinyGps.location.age(), tinyGps.location.isValid(), 5);
    printDateTime(tinyGps.date, tinyGps.time);
    printFloat(tinyGps.altitude.meters(), tinyGps.altitude.isValid(), 7, 2);
    printFloat(tinyGps.course.deg(), tinyGps.course.isValid(), 7, 2);
    printFloat(tinyGps.speed.kmph(), tinyGps.speed.isValid(), 6, 2);
    printStr(tinyGps.course.isValid() ? TinyGPSPlus::cardinal(tinyGps.course.deg()) : "*** ", 6);
    #endif
  } while(!tinyGps.location.isValid() || !tinyGps.date.isValid());
#else
  do {
    delay(500);
    oled.setCursor(0,0);
    oled.print("waiting Valid data");
#ifdef DEBUG_SERIAL
    Serial.println("waiting for Valid data");
#endif
    if (GPSRaw.available()) {  // if recived serial signal
      recvStr();   // read serial data to string buffer
    }
#ifdef DEBUG_SERIAL
    Serial.print(strbuf);
#endif
    strbuf2=strstr(strbuf,"$GNRMC");
    if (strbuf2) { // if RMC line
      offset = strip_NMEA(strbuf2, 0, 1); // s1 should should be $GNRMC
      offset = strip_NMEA(strbuf2, offset, 1); // utcTime
      strcpy(utcTime, s1);
      offset = strip_NMEA(strbuf2, offset, 1); // status
      strcpy(statGPS, s1);
      offset = strip_NMEA(strbuf2, offset, 1); // latitue
      strcpy(latitude, s1);
      offset = strip_NMEA(strbuf2, offset, 1); // N/W
      strcpy(NS, s1);
      offset = strip_NMEA(strbuf2, offset, 1); // longitude
      strcpy(longtude, s1);
      offset = strip_NMEA(strbuf2, offset, 1); // W/E
      strcpy(WE, s1);
      offset = strip_NMEA(strbuf2, offset, 3); // utcDate
      strcpy(utcDate, s1);
      gpsDate(utcDate);
      gpsTime(utcTime);
      break;
    }
  } while(1);
#endif

// initialize SD card
  filename[0]='\0';
  oled.clear();
  oled.setCursor(0,0);
  oled.printf("%s version: %s",PROGRAM,VERSION);
  oled.setCursor(0,6);
  oled.print("Init SD card");
  pinMode(SD_CHIP_SELECT, OUTPUT);
  if (SD.begin(SD_CHIP_SELECT)) {
    fileEnable = checkSDFile();
#ifdef DEBUG_SERIAL
    Serial.println("SD begin succeeded.");
    Serial.print("file name:");
    Serial.println(filename);
#endif
  } else {
    oled.setCursor(0,12);
//    oled.clearToEOL();
    oled.println("SD begin failed.");
#ifdef DEBUG_SERIAL
    Serial.println("SD begin failed.");
#endif
    fileEnable=false;
  }
  logFileOpened=false;

  // configure output of GM - 8013T
  configure_GP8013T();

  oled.setCursor(0,0);
  oled.clearToEOL();

  // enable timer2
#ifdef FLUSH_TIMER_ENABLE
  #ifdef STM32duino
  myTim->attacheIntterrpt(flushSD);
  myTim->setOverflow(60000,MICROSEC_FORMAT);
  myTim->resume();
  #else
  MsTimer2::set(60000, flushSD);
  MsTimer2::start();
  #endif
#endif

  runMode = 0;
  digitalWrite(LED_PIN_NO, LED_OFF);
}

void loop()
{
  int swStatus;

  swStatus = digitalRead(SW_PIN_NO);
  if (runMode == 1 && swStatus == LOW) {
    runMode = 0; // logging turn off
#ifdef DEBUG_SERIAL
    Serial.println("Logging stopped");
#endif
    digitalWrite(LED_PIN_NO, LED_OFF);
    if (logFileOpened == true) {
      logFile.close();
      logFileOpened = false;
    }
  } else if (runMode == 0 && swStatus == HIGH) { // logging turn on
    runMode = 1;
    if (logFileOpened == false) {
      if(!fileEnable) {
        fileEnable = checkSDFile();
      }
      if(fileEnable) {
        logFile = SD.open(filename, FILE_WRITE);
      }

      if(!logFile || !fileEnable) {
        oled.setCursor(0,6);
        oled.print("Can't open logfile");
      } else {
        logFileOpened=true;
#ifdef DEBUG_SERIAL
        Serial.println("Logging Started.");
#endif
        digitalWrite(LED_PIN_NO, LED_ON);
      }
    }
  }
  doLogging();
}

void doLogging()
{
  char utcTime[10], utcDate[7];
  char latitude[11], longtude[12];
  char NS[2], WE[2];
  char statGPS[2];
  int offset;

  if (GPSRaw.available()) {  // if recived serial signal
	//    digitalWrite(LED_PIN_NO,LED_ON);
    recvStr();   // read serial data to string buffer
#ifdef DEBUG_SERIAL
    Serial.print(strbuf);
#endif
    if (logFileOpened == true) {
      logFile.print(strbuf);
      logFile.flush();
    }
    // digitalWrite(LED_PIN_NO,LED_OFF);

    // Display date/time/latitude/longitude
    offset = strip_NMEA(strbuf, 0, 1);
    //      strcpy(GPSStr,s1);
    if (strcmp(s1, "$GNRMC") == 0) { // if RMC line
      offset = strip_NMEA(strbuf, offset, 1); // utcTime
      strcpy(utcTime, s1);
      offset = strip_NMEA(strbuf, offset, 1); // status
      strcpy(statGPS, s1);
      offset = strip_NMEA(strbuf, offset, 1); // latitue
      strcpy(latitude, s1);
      offset = strip_NMEA(strbuf, offset, 1); // N/W
      strcpy(NS, s1);
      offset = strip_NMEA(strbuf, offset, 1); // longitude
      strcpy(longtude, s1);
      offset = strip_NMEA(strbuf, offset, 1); // W/E
      strcpy(WE, s1);
      offset = strip_NMEA(strbuf, offset, 3); // utcDate
      strcpy(utcDate, s1);

      gpsDate(utcDate);
      gpsTime(utcTime);
      UTCtoLT();

      oled.setCursor(0,0);
      sprintf(strbuf, "%02d:%02d:%02d", gpsHour,gpsMin,gpsSec);
      oled.print(strbuf);

      oled.setCursor(64,0);
      sprintf(strbuf, "%02d/%02d/%02d", gpsYear%100,gpsMonth,gpsDay);
      oled.print(strbuf);

      if (strchr(statGPS, 'A')) {
        oled.setCursor(0,2);
        oled.print(NS);
        oled.print(latitude);
        oled.setCursor(0,4);
        oled.print(WE);
        oled.print(longtude);
#ifdef DEBUG_SERIAL
        Serial.print(NS);
        Serial.print(latitude);
        Serial.print(" ");
        Serial.print(WE);
        Serial.println(longtude);
#endif
      } else {
        oled.setCursor(0,2);
        oled.print("GPS invalid");
      }
    }
  }
}

// recieve string from GPS
void recvStr()
{
  int i = 0;
  char c;
  while (1) {
    if (GPSRaw.available()) {
      c = GPSRaw.read();
      strbuf[i] = c;
      if (c == '\n') break;
      i++;
    }
  }
  i++;
  strbuf[i] = '\0';  // \0: end of string
}

// get info from NMEA sentence
int strip_NMEA(char *orig, int offset, int count)
{
  char *str0, *s0;
  int i, len;

  for (i = 0; i < count; i++) {
    str0 = orig + offset;
    s0 = strchr(str0, ',');
    len = strlen(str0) - strlen(s0);
    strncpy(s1, str0, len); // len < BUF2SIZE +1 assumed
    s1[len] = '\0';
    offset += strlen(s1) + 1;
  }

  return offset;
}

bool checkSDFile()
{
  // check log file
  // int i, loopmax = 100;
  bool fileNameSet;

  oled.setCursor(0,6);

  fileNameSet=setFileName();
  if(strlen(filename)==0)
    strcpy(filename,"GPtemp.txt");
  oled.println("Opening log file");
#ifdef DEBUG_SERIAL
  Serial.print("Logfile:");
  Serial.print(filename);
  Serial.println(" opened");
#endif

// open log file
  logFile = SD.open(filename, FILE_WRITE);
  if (!logFile) {
    oled.setCursor(0,6);
    oled.print("Can't open logfile");
#ifdef DEBUG_SERIAL
    Serial.println("Can't open logfile");
#endif
    return false;
  }
// logifle opened succesfully
  oled.clear();
  oled.setCursor(0,0);
  oled.print("Log file opened.");
  oled.setCursor(0,6);
  oled.clearToEOL();
  oled.print(filename);
  logFile.close();
  if(fileNameSet) {
    SdFile::dateTimeCallback( &dateTime );
  }
#ifdef DEBUG_SERIAL
  Serial.println("log file opened.");
#endif

  return true;
}

// send NMEA command with checksum to gps (hardware serial)
void send_nmea_command(const char *p)
{
  uint8_t checksum = 0;
  GPSRaw.print('$');
  do {
    char c = *p++;
    if (c) {
      checksum ^= (uint8_t)c;
      GPSRaw.print(c);
    }
    else {
      break;
    }
  }
  while (1);
  GPSRaw.print('*');
  GPSRaw.println(checksum, HEX);
}

void send_PUBX_packet(const char *p)
{
  uint8_t checksum = 0;
  GPSRaw.print('$');
  do {
    char c = *p++;
    if (c) {
      checksum ^= (uint8_t)c;
      GPSRaw.print(c);
    }
    else {
      break;
    }
  }
  while (1);
  GPSRaw.print('*');
  GPSRaw.println(checksum, HEX);
}

// $GNRMC, $GNVTG, $GNGGA, $GPGSV, $GLGSV, $GNGLL, $GNGSA
void configure_GP8013T()
{
  // set NMEA sentence output rate
  // "$PUBX,40", followed by
  // msgID, 
  // output rate on DDC
  // output rate on USART1
  // output rate on USART2
  // output rate on USB
  // output rate on SPI
  // 0 (reserved)
  // and "*" + checksum + CRLF
  send_PUBX_packet("PUBX,40,RMC,0,5,0,0,0,0");
  send_PUBX_packet("PUBX,40,VTG,0,5,0,0,0,0");
  send_PUBX_packet("PUBX,40,GGA,0,5,0,0,0,0");
  send_PUBX_packet("PUBX,40,GSV,0,5,0,0,0,0");
  send_PUBX_packet("PUBX,40,GLL,0,5,0,0,0,0");
  send_PUBX_packet("PUBX,40,GSA,0,5,0,0,0,0");
}

void dateTime(uint16_t* date, uint16_t* time)
{
  // GPSやRTCから日付と時間を取得
  // FAT_DATEマクロでフィールドを埋めて日付を返す
  *date = FAT_DATE(gpsYear + 2000, gpsMonth, gpsDay);

  // FAT_TIMEマクロでフィールドを埋めて時間を返す
  *time = FAT_TIME(gpsHour, gpsMin, gpsSec);
}

void gpsTime(const char *utcTime)
{
  char s[3];
  mysubstr(s,utcTime,0,2);
  gpsHour=atoi(s);
  mysubstr(s,utcTime,2,2);
  gpsMin=atoi(s);
  mysubstr(s,utcTime,4,2);
  gpsSec=atoi(s);
}

void gpsDate(const char *utcDate)
{
  char s[3];
  mysubstr(s,utcDate,4,2);
  gpsYear = atoi(s);
  mysubstr(s,utcDate,2,2);
  gpsMonth = atoi(s);
  mysubstr(s,utcDate,0,2);
  gpsDay = atoi(s);
}

void UTCtoLT()
{
//  int leap = (gpsYear % 4) * 4 / gpsYear - (gpsYear % 100) * 100 / gpsYear + (gpsYear % 400) * 400 / gpsYear ;
  int leap = (gpsYear / 4) * 4 / gpsYear ;
  int DaysAMonth[12] = {31, 28 + leap, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  gpsHour += TimeZone;
  if (gpsHour < 0)
  {
    gpsHour += 24;
    gpsDay -= 1;
    if (gpsDay < 1)
    {
      if (gpsMonth == 1)
      {
        gpsMonth = 12;
        gpsYear -= 1;
      }
      else
      {
        gpsMonth -= 1;
      }
      gpsDay = DaysAMonth[gpsMonth - 1];
    }
  }
  if (gpsHour >= 24)
  {
    gpsHour -= 24;
    gpsDay += 1;
    if (gpsDay > DaysAMonth[gpsMonth - 1])
    {
      gpsDay = 1;
      gpsMonth += 1;
      if (gpsMonth > 12) {
        gpsYear += 1;
        gpsMonth = 1;
      }
    }
  }
}

int mysubstr(char *t, const char *s, int pos, unsigned int len )
{
//    if( pos < 0 || len < 0 || len > strlen(s) )
    if( pos < 0 || len > strlen(s) )
        return -1;
    for( s += pos; *s != '\0' && len > 0; len-- )
        *t++ = *s++;
    *t = '\0';
    return 0;
}

// UTC -> (gpsHour, gpsMin, gpsSec)
/* void gpsTime0(uint16_t UTC) */
/* { */
/*   gpsHour = int(UTC / 10000); */
/*   gpsMin = int(UTC % 10000 / 100); */
/*   gpsSec = UTC % 100; */
/* } */
// Date ->(gpsYear,gpsMonth,gpsYear)
/* void gpsDate0(uint16_t dateRead) */
/* { */
/*   gpsDay = int(dateRead / 10000); */
/*   gpsMonth = int(dateRead % 10000 / 100); */
/*   gpsYear = dateRead % 100; //last 2 digits, e.g. 2013-> 13 */
/* } */

/* // Latitude/Longitude */
/*   void gpsLatLong(int lat1, int lat2, int long1, int long2) */
/*   { */
/*   gpsLat = int(lat1/100) + (lat1%100)/60.0 + float(lat2)/10000.0/60.0; */
/*   gpsLong = int(long1/100) + (long1%100)/60.0 + float(long2)/10000.0/60.0; */
/*   } */

bool setFileName()
{
  smartDelay(1000);
  if (tinyGps.date.isValid())
  {
#ifdef DEBUG_SERIAL
    Serial.println("Date for filename fixed.");
#endif
    gpsMonth=tinyGps.date.month();
    gpsYear=tinyGps.date.year() % 100;
    gpsDay=tinyGps.date.day();
    UTCtoLT();
    sprintf(filename, "GP%02d%02d%02d.txt", gpsYear,gpsMonth,gpsDay);
    return true;
  }
	// digitalWrite(LED_PIN_NO,LED_OFF);
#ifdef DEBUG_SERIAL
    Serial.println("Date invalid.");
#endif
  return false;
}

void flushSD()
{
  if (logFileOpened == true) {
    digitalWrite(LED_PIN_NO, LED_OFF);
    logFile.flush();
    oled.setCursor(0,6);
    oled.clearToEOL();
    oled.print(filename);
    delay(500);
    digitalWrite(LED_PIN_NO, LED_ON);
  }
}

void log_to_file()
{
  logFile.print(gpsYear);  logFile.print(",");
  logFile.print(gpsMonth);  logFile.print(",");
  logFile.print(gpsDay);  logFile.print(",");
  logFile.print(gpsHour);  logFile.print(",");
  logFile.print(gpsMin);  logFile.print(",");
  logFile.print(gpsSec);  logFile.print(",");
  sprintf(strbuf,"%lf",tinyGps.location.lat());
  logFile.print(strbuf);  logFile.print(",");
  sprintf(strbuf,"%lf",tinyGps.location.lng());
  logFile.print(strbuf);  logFile.print(",");
  logFile.print(tinyGps.altitude.meters()); logFile.print(",");
  logFile.print(tinyGps.course.deg());logFile.print(",");
  logFile.print(tinyGps.speed.kmph());
  logFile.println("");

}

// This custom version of delay() ensures that the gps object
// is being "fed".
static void smartDelay(unsigned long ms)
{
  #ifdef USE_TINYGPS
  unsigned long start = millis();
  do
  {
    while (GPSRaw.available())
      tinyGps.encode(GPSRaw.read());
  } while (millis() - start < ms);
  #else
  delay(ms);
  #endif
}
