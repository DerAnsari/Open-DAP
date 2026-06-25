#include <Arduino.h>
#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include <vector>
#include "AudioFileSourceSD.h"
#include "AudioFileSourceID3.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputI2S.h"
#include <Adafruit_ILI9341.h>
#include <Adafruit_GFX.h>

// --- SD Card (SPI) ---
#define SD_MISO 13
#define SD_MOSI 11
#define SD_CLK  12
#define SD_CS   10

// --- DAC (I2S) ---
#define I2S_BCK 4
#define I2S_WS  5
#define I2S_DIN 6

// --- Display ---
#define TFT_CS  40
#define TFT_DC  15
#define TFT_RST 38
#define TFT_BL  39

// --- Buttons ---
#define BTN_DPAD_UP    41
#define BTN_DPAD_DOWN  2
#define BTN_DPAD_LEFT  1
#define BTN_DPAD_RIGHT 42
#define BTN_VOL_UP     18
#define BTN_VOL_DOWN   16
#define BTN_SHUFFLE    46
#define BTN_PREV       8
#define BTN_PLAY       3
#define BTN_NEXT       17

void scanSDCard(fs::FS &fs, const char *dirname);
void handleButtons();
void drawUI();
void playTrack(int index);
void stopTrack();

std::vector<String> mp3Files;
int currentTrackIndex = 0;
bool isPlaying = false;
bool uiNeedsUpdate = true;

AudioGeneratorMP3 *mp3 = nullptr;
AudioFileSourceSD *file = nullptr;
AudioFileSourceID3 *id3 = nullptr;
AudioOutputI2S *out = nullptr;

int currentVolume = 50;
float volumeGain = 0.5;

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- Starting DAP ---");

  // Backlight
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // Display
  tft.begin();
  tft.setRotation(3);
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(60, 100);
  tft.println("Booting...");

  // Buttons
  const int buttons[] = {BTN_DPAD_UP, BTN_DPAD_DOWN, BTN_DPAD_LEFT, BTN_DPAD_RIGHT,
                         BTN_VOL_UP, BTN_VOL_DOWN, BTN_SHUFFLE, BTN_PREV, BTN_PLAY, BTN_NEXT};
  for (int btn : buttons) {
    pinMode(btn, INPUT_PULLUP);
  }

  // SD
  SPI.begin(SD_CLK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, SPI, 16000000)) {
    tft.fillScreen(ILI9341_RED);
    tft.setCursor(20, 100);
    tft.println("SD Mount Failed!");
    Serial.println("SD Error! Halting...");
    while (1) delay(1000);
  }

  scanSDCard(SD, "/");

  // Audio
  out = new AudioOutputI2S();
  out->SetPinout(I2S_BCK, I2S_WS, I2S_DIN);
  out->SetGain(volumeGain);
  mp3 = new AudioGeneratorMP3();

  if (!mp3Files.empty()) {
    playTrack(currentTrackIndex);
  } else {
    tft.fillScreen(ILI9341_BLACK);
    tft.setCursor(20, 100);
    tft.println("No MP3s found!");
  }
}

void loop() {
  if (isPlaying && mp3->isRunning()) {
    if (!mp3->loop()) {
      currentTrackIndex = (currentTrackIndex + 1) % mp3Files.size();
      playTrack(currentTrackIndex);
    }
  }

  handleButtons();

  if (uiNeedsUpdate) {
    drawUI();
    uiNeedsUpdate = false;
  }
}

void drawUI() {
  tft.fillScreen(ILI9341_BLACK);

  // Status bar
  tft.setTextSize(2);
  tft.setTextColor(isPlaying ? ILI9341_GREEN : ILI9341_YELLOW);
  tft.setCursor(10, 10);
  tft.println(isPlaying ? ">> PLAYING" : "|| PAUSED");

  // Track name
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 50);
  if (!mp3Files.empty()) {
    String name = mp3Files[currentTrackIndex];
    // strip leading slash
    if (name.startsWith("/")) name = name.substring(1);
    tft.println(name);
  } else {
    tft.println("No tracks found");
  }

  // Track number
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(10, 90);
  tft.printf("Track %d / %d", currentTrackIndex + 1, mp3Files.size());

  // Volume bar
  tft.setCursor(10, 115);
  tft.setTextColor(ILI9341_WHITE);
  tft.printf("Vol: %d%%", currentVolume);
  tft.fillRect(10, 130, map(currentVolume, 0, 100, 0, 300), 10, ILI9341_CYAN);
  tft.drawRect(10, 130, 300, 10, ILI9341_WHITE);
}

void handleButtons() {
  static unsigned long lastButtonPress = 0;
  if (millis() - lastButtonPress < 250) return;

  bool buttonPressed = false;

  if (digitalRead(BTN_PLAY) == LOW) {
    isPlaying = !isPlaying;
    out->SetGain(isPlaying ? volumeGain : 0.0);
    buttonPressed = true;
  } else if (digitalRead(BTN_NEXT) == LOW) {
    currentTrackIndex = (currentTrackIndex + 1) % mp3Files.size();
    playTrack(currentTrackIndex);
    buttonPressed = true;
  } else if (digitalRead(BTN_PREV) == LOW) {
    currentTrackIndex = (currentTrackIndex - 1 + mp3Files.size()) % mp3Files.size();
    playTrack(currentTrackIndex);
    buttonPressed = true;
  } else if (digitalRead(BTN_VOL_UP) == LOW) {
    currentVolume = min(100, currentVolume + 5);
    volumeGain = currentVolume / 100.0;
    out->SetGain(volumeGain);
    buttonPressed = true;
  } else if (digitalRead(BTN_VOL_DOWN) == LOW) {
    currentVolume = max(0, currentVolume - 5);
    volumeGain = currentVolume / 100.0;
    out->SetGain(volumeGain);
    buttonPressed = true;
  } else if (digitalRead(BTN_SHUFFLE) == LOW) {
    Serial.println("-> Shuffle (not implemented yet)");
    buttonPressed = true;
  } else if (digitalRead(BTN_DPAD_UP) == LOW) {
    buttonPressed = true;
  } else if (digitalRead(BTN_DPAD_DOWN) == LOW) {
    buttonPressed = true;
  } else if (digitalRead(BTN_DPAD_LEFT) == LOW) {
    buttonPressed = true;
  } else if (digitalRead(BTN_DPAD_RIGHT) == LOW) {
    buttonPressed = true;
  }

  if (buttonPressed) {
    uiNeedsUpdate = true;
    lastButtonPress = millis();
  }
}

void scanSDCard(fs::FS &fs, const char *dirname) {
  Serial.printf("Scanning: %s\n", dirname);
  mp3Files.clear();
  File root = fs.open(dirname);
  if (!root || !root.isDirectory()) return;
  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String fileName = f.name();
      if (fileName.endsWith(".mp3") || fileName.endsWith(".MP3")) {
        if (!fileName.startsWith("/")) fileName = "/" + fileName;
        mp3Files.push_back(fileName);
      }
    }
    f = root.openNextFile();
  }
  Serial.printf("Found %d MP3s\n", mp3Files.size());
}

void stopTrack() {
  if (mp3 && mp3->isRunning()) mp3->stop();
  if (id3) { delete id3; id3 = nullptr; }
  if (file) { file->close(); delete file; file = nullptr; }
}

void playTrack(int index) {
  stopTrack();
  if (mp3Files.empty()) return;
  String trackName = mp3Files[index];
  Serial.printf("Playing: %s\n", trackName.c_str());
  file = new AudioFileSourceSD(trackName.c_str());
  id3 = new AudioFileSourceID3(file);
  if (!mp3->begin(id3, out)) {
    Serial.println("MP3 decoder failed!");
  }
  isPlaying = true;
  uiNeedsUpdate = true;
}