#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>
#include <SPIFFS.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>
#include <Wire.h>


// 🔘 Các nút
#define PIN_BUTTON_up 13  
#define PIN_BUTTON_down 12  
#define PIN_BUTTON_right 14
#define PIN_BUTTON_left 25
#define PIN_BUTTON_center 33



// 🔊 DFPlayer Mini
#define PIN_MP3_TX 26  // Gắn vào RX module
#define PIN_MP3_RX 27  // Gắn vào TX module
SoftwareSerial softwareSerial(PIN_MP3_RX, PIN_MP3_TX);
DFRobotDFPlayerMini player;



/******************************************************
 * 📺 KHỞI TẠO MÀN HÌNH TFT
 ******************************************************/
TFT_eSPI tft = TFT_eSPI();     // Đối tượng điều khiển màn hình
// 📦 CALLBACK: HIỂN THỊ JPEG LÊN MÀN HÌNH
bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  tft.pushImage(x, y, w, h, bitmap);
  return true;
}


/******************************************************
 * 🔄 ENUM & TRẠNG THÁI HƯỚNG
 ******************************************************/
enum huongchon { UP = 0, DOWN, LEFT, RIGHT, CENTER, NONE };
huongchon ttcu = NONE;
huongchon tthientai = UP;

/******************************************************
 * 🎮 ĐỌC button
 ******************************************************/
bool button_up     = false;
bool button_down   = false;
bool button_left   = false;
bool button_right  = false;
bool button_center = false;

void button(){
  button_up     = (digitalRead(PIN_BUTTON_up)     == LOW);
  button_down   = (digitalRead(PIN_BUTTON_down)   == LOW);
  button_left   = (digitalRead(PIN_BUTTON_left)   == LOW);
  button_right  = (digitalRead(PIN_BUTTON_right)  == LOW);
  button_center = (digitalRead(PIN_BUTTON_center) == LOW);
}

/******************************************************
 * 🎮 ĐỌC HƯỚNG
 ******************************************************/
huongchon dochuong() {
if(button_down) return DOWN;
if(button_up)   return UP;
if(button_left) return LEFT;
if(button_right) return RIGHT;
if(button_center) return CENTER;
return NONE;
}
/******************************************************
 * 🎮 Wavefrom
 ******************************************************/
const char* trackNames[] = {"Your Simle", "Trinh", "NightCity",
                            "Anh Vui","Wrong Time","2 5",
                            "Ghe Qua","Ve Ben Anh","ChanhLongThuongCo",
                            "Luyen","Co Giang Tinh","Danh Doi"};  // Tên bài hát tương ứng

void hsvToRgb(float h, float s, float v, uint8_t &r, uint8_t &g, uint8_t &b) {
  int i = int(h / 60.0) % 6;
  float f = h / 60.0 - i;
  float p = v * (1 - s);
  float q = v * (1 - f * s);
  float t = v * (1 - (1 - f) * s);

  float rf, gf, bf;
  switch (i) {
    case 0: rf = v; gf = t; bf = p; break;
    case 1: rf = q; gf = v; bf = p; break;
    case 2: rf = p; gf = v; bf = t; break;
    case 3: rf = p; gf = q; bf = v; break;
    case 4: rf = t; gf = p; bf = v; break;
    case 5: rf = v; gf = p; bf = q; break;
  }

  r = uint8_t(rf * 255);
  g = uint8_t(gf * 255);
  b = uint8_t(bf * 255);
}


void drawWaveform(int track, int volume) {
  static unsigned long lastUpdate = 0;
  const unsigned long updateInterval = 80;
  const int numBars = 32;
  const int maxHeight = 40;
  const int blockSize = 4;
  int baseY = 120;

  if (millis() - lastUpdate >= updateInterval) {
    lastUpdate = millis();

    // Xóa vùng waveform
    tft.fillRect(0, baseY - maxHeight, 128, maxHeight, TFT_BLACK);

    for (int i = 0; i < numBars; i++) {
      int barHeight = random(10, maxHeight + 1);
      int barX = i * 4;
      int barWidth = 3;
      int numBlocks = barHeight / blockSize;

      for (int j = 0; j < numBlocks; j++) {
        int y = baseY - (j + 1) * blockSize;

        // Gradient cầu vồng từ dưới lên
        float t = (float)j / (float)numBlocks; // 0 → 1
        float hue = fmod((millis() / 30.0 + t * 180 + i * 4), 360.0); // Tạo hiệu ứng cầu vồng động
        uint8_t r, g, b;
        hsvToRgb(hue, 1.0, 1.0, r, g, b);

        uint16_t color = tft.color565(r, g, b);
        tft.fillRect(barX, y, barWidth, blockSize, color);
      }
    }
  }

  // Tên bài hát góc trái
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(2, 2);
  tft.print(trackNames[track - 1]);

  // Volume góc phải
  tft.setCursor(90, 2);
  tft.printf("Vol:%d", volume);

  // Ảnh thumbnail ở giữa
  char imgPath[32];
  sprintf(imgPath, "/anh%d.jpg", track);
  if (SPIFFS.exists(imgPath)) {
    TJpgDec.drawFsJpg(10, 20, imgPath);
  } else {
    tft.setCursor(32, 40);
    tft.print("No Img");
  }
}

/******************************************************
 * 🎮 ĐỌC thẻ nhớ nhạc
 ******************************************************/
int track = 1;
int volume = 20;
bool isPaused = false;

void nhacthenho() {
  static unsigned long lastButtonTime = 0;

  const int debounceDelay = 250;
  const int maxTrack = 12;
  const int maxVolume = 30;
  const int minVolume = 0;

  if (millis() - lastButtonTime > debounceDelay) {
    button();  // Cập nhật nút nhấn

    if (button_left) {
      track++;
      if (track > maxTrack) track = 1;
      player.play(track);
      isPaused = false;
      tft.fillScreen(TFT_BLACK);
      lastButtonTime = millis();
    }

    if (button_right) {
      track--;
      if (track < 1) track = maxTrack;
      player.play(track);
      isPaused = false;
      tft.fillScreen(TFT_BLACK);
      lastButtonTime = millis();
    }

    if (button_up) {
      volume++;
      if (volume > maxVolume) volume = maxVolume;
      player.volume(volume);
      lastButtonTime = millis();
    }

    if (button_down) {
      volume--;
      if (volume < minVolume) volume = minVolume;
      player.volume(volume);
      lastButtonTime = millis();
    }

    if (button_center) {
      if (!isPaused) player.pause(); else player.start();
      isPaused = !isPaused;
      lastButtonTime = millis();
    }
  }
 
  drawWaveform(track, volume);  // 🟦 Vẽ waveform ở đây

}
/******************************************************
 * 🎮 setup menu
 ******************************************************/

/******************************************************
 * 🎮 SETUP
 ******************************************************/
void setup() {
 
  Serial.begin(9600);

  // TFT
  tft.begin();
  tft.setRotation(3);
  tft.fillScreen(TFT_BLACK);

  // SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("❌ Không thể mount SPIFFS!");
    while (1);
  }

  // JPEG decoder
  TJpgDec.setJpgScale(1);
  TJpgDec.setSwapBytes(true);
  TJpgDec.setCallback(tft_output);

  // Nút nhấn
  pinMode(PIN_BUTTON_center, INPUT_PULLUP);
  pinMode(PIN_BUTTON_down, INPUT_PULLUP);
  pinMode(PIN_BUTTON_left, INPUT_PULLUP);
  pinMode(PIN_BUTTON_right, INPUT_PULLUP);
  pinMode(PIN_BUTTON_up,INPUT_PULLUP);

  // DFPlayer
  softwareSerial.begin(9600);
  if (!player.begin(softwareSerial)) {
    Serial.println("❌ Không kết nối được DFPlayer!");
    while (1);
  }
  Serial.println("✅ DFPlayer sẵn sàng");
  player.play(track);
}

/******************************************************
 * 🎮 LOOP
 ******************************************************/
void loop() {
  nhacthenho();
}



