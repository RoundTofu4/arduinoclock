#include <RtcDS1302.h>
#include "SevSeg.h"
#include <DFRobot_DHT11.h>
DFRobot_DHT11 DHT;
#define DHT11_PIN 8
ThreeWire myWire(10,11,9);//DAT, CLK, RST
RtcDS1302<ThreeWire> Rtc(myWire);
SevSeg sevseg; //Instantiate a seven segment controller object
String hou, min, sec, disp, tem, hum;
bool showingDht = false;
int lastSecond = -1;

// Buffer untuk menerima perintah sinkronisasi waktu via Serial secara non-blocking
char serialBuf[32];
byte serialIdx = 0;

void handleSerialSync() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialIdx > 0) {
        serialBuf[serialIdx] = '\0';
        int y, m, d, hh, mm, ss;
        // Format: T:YYYY,MM,DD,HH,MM,SS (contoh: T:2026,12,06,00,00,02)
        if (sscanf(serialBuf, "T:%d,%d,%d,%d,%d,%d", &y, &m, &d, &hh, &mm, &ss) == 6) {
          if (Rtc.GetIsWriteProtected()) {
            Rtc.SetIsWriteProtected(false);
          }
          if (!Rtc.GetIsRunning()) {
            Rtc.SetIsRunning(true);
          }
          Rtc.SetDateTime(RtcDateTime(y, m, d, hh, mm, ss));
          lastSecond = -1; // Paksa tampilan langsung refresh ke waktu baru
          Serial.println("OK");
        }
        serialIdx = 0;
      }
    } else if (serialIdx < sizeof(serialBuf) - 1) {
      serialBuf[serialIdx++] = c;
    }
  }
}

void setup() {
  Serial.begin(9600);
  Rtc.Begin();

// D4 D5
// A  D2
// F  D3
// D3 D6
// D2 D7
// B  D12
// E  D4
// D  A5
// DP A4
// C  A3
// G  A2
// D1 A1

  byte numDigits = 4;
  byte digitPins[] = {5, 6, 7, A1};
  byte segmentPins[] = {2, 12, A3, A5, 4, 3, A2, A4};
  bool resistorsOnSegments = true; // 'false' means resistors are on digit pins
  byte hardwareConfig = COMMON_CATHODE; // See README.md for options
  bool updateWithDelays = true; // Default 'false' is Recommended
  bool leadingZeros = true; // Use 'true' if you'd like to keep the leading zeros
  bool disableDecPoint = false; // Use 'true' if your decimal point doesn't exist or isn't connected
  
  sevseg.begin(hardwareConfig, numDigits, digitPins, segmentPins, resistorsOnSegments,
  updateWithDelays, leadingZeros, disableDecPoint);
  sevseg.setBrightness(90);
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
  //Rtc.SetDateTime(compiled); //untuk set waktu inisialisasi ketika sketch diupload
  //Rtc.SetDateTime(RtcDateTime(2026, 12, 06, 23, 59, 50)); //untuk testing set manual
}

void loop() {
  handleSerialSync();

  RtcDateTime now = Rtc.GetDateTime();
  int currentSecond = now.Second();
  // Jalankan hanya sekali setiap detik berganti
  if (currentSecond != lastSecond) {
    lastSecond = currentSecond;
    if (currentSecond % 20 == 0 && showingDht == false) {
      DHT.read(DHT11_PIN);
      int temp = constrain(DHT.temperature, 0, 99);
      int humi = constrain(DHT.humidity, 0, 99);
      tem = (temp < 10 ? "0" : "") + String(temp);
      hum = (humi < 10 ? "0" : "") + String(humi);
      disp = tem + hum;
      digitalWrite(13, 1);
      showingDht = true;
    }
    else if (currentSecond % 5 == 0) {
      hou = (now.Hour() < 10 ? "0" : "") + String(now.Hour());
      min = (now.Minute() < 10 ? "0" : "") + String(now.Minute());
      disp = hou + min;
      digitalWrite(13, 0);
      showingDht = false;
    }

    if (disp.length() > 0) {
      int decPoint = showingDht ? -1 : ((currentSecond % 2 == 0) ? 2 : -1);
      sevseg.setNumber(disp.toInt(), decPoint);
    }
  }
  sevseg.refreshDisplay(); // Selalu berjalan tanpa terblokir delay()
}
