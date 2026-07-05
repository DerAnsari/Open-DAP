#include <Arduino.h>
#include <Adafruit_SH110X.h>
#include <Adafruit_GFX.h>
#include <SPI.h>
#include <SD.h>
#include <vector>
#include <Wire.h>

using std::vector;

#define BTN_UP        41
#define BTN_DOWN       2
#define BTN_LEFT       1
#define BTN_RIGHT     42
#define BTN_VOL_UP    16
#define BTN_VOL_DOWN  18
#define BTN_SHUFFLE   46
#define BTN_PREV       8
#define BTN_PLAY       3
#define BTN_NEXT      17

#define PIN_SD_MISO   13
#define PIN_SD_MOSI   11
#define PIN_SD_SCK    12
#define PIN_SD_CS     10

#define PIN_OLED_SDA  48
#define PIN_OLED_SCL  47


// Define screen dimensions and address 
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define SCREEN_ADDRESS 0x3C

//Display object
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

//Vector of all music files
vector<String> music;

// Array of all pins 
const uint8_t btns[] = {
  BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_VOL_UP, 
  BTN_VOL_DOWN, BTN_SHUFFLE, BTN_PREV, BTN_PLAY, BTN_NEXT 
};

// State variable to persistently hold what should be on the screen
String currentScreenMsg = "Ready!";

//function prototypes
void initializeDisplay();
void displayText(const char* text);
bool btnPressed(int pin);
void scanCard();

void setup() {
  Serial.begin(115200);
  delay(300);

  for (auto i : btns) {
    pinMode(i, INPUT_PULLUP);
  }

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  initializeDisplay();  

  rgbLedWrite(48, 0, 0, 0);

  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);

  if (!SD.begin(PIN_SD_CS)) {
    Serial.println("SD Card initialization failed! Check wiring or CS pin.");
    displayText("SD Init Failed!");
    while(1); 
  }
  Serial.println("SD Card initialized successfully.");

  scanCard();
}

void loop() {
  if (btnPressed(BTN_NEXT)) {
    Serial.println("Next button Pressed");
    currentScreenMsg = "Next button Pressed";
    delay(200); 
  }
  if (btnPressed(BTN_PREV)) {
    Serial.println("Previous button Pressed");
    currentScreenMsg = "Previous button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_VOL_UP)) {
    Serial.println("Vol up button Pressed");
    currentScreenMsg = "Vol up button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_VOL_DOWN)) {
    Serial.println("Vol down button Pressed");
    currentScreenMsg = "Vol down button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_SHUFFLE)) {
    Serial.println("Shuffle button Pressed");
    currentScreenMsg = "Shuffle button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_RIGHT)) {
    Serial.println("D-pad right button Pressed");
    currentScreenMsg = "D-pad right button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_DOWN)) {
    Serial.println("D-pad down button Pressed");
    currentScreenMsg = "D-pad down button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_UP)) {
    Serial.println("D-pad up button Pressed");
    currentScreenMsg = "D-pad up button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_PLAY)) {
    Serial.println("Play button Pressed");
    currentScreenMsg = "Play button Pressed";
    delay(200);
  }
  if (btnPressed(BTN_LEFT)) {
    Serial.println("D-pad left button Pressed");
    currentScreenMsg = "D-pad left button Pressed";
    delay(200);
  }

  // This updates the screen every frame with the active state message
  displayText(currentScreenMsg.c_str());
  
  delay(10);
}

// Helper function to check if a button is pressed
bool btnPressed(int pin) {
  return digitalRead(pin) == LOW;
}

void initializeDisplay() {
  if(!display.begin(SCREEN_ADDRESS, true)) { 
    Serial.println(F("SH1106 allocation failed. Check your wiring!"));
    for(;;);
  }

  // Clear the buffer (removes any random noise or the Adafruit logo)
  display.clearDisplay();
  display.display();

  // Configure text properties
  display.setTextSize(1);             // Normal 1:1 pixel scale
  display.setTextColor(SH110X_WHITE); // Draw white text
  
  // Line 1
  display.setCursor(0, 10);           // Start at top-left corner (X=0, Y=10)
  display.println("OLED Initialized!");

  // Line 2 (Bigger font size)
  display.setTextSize(2);             // Double scale text
  display.setCursor(0, 30);           // Move cursor down (X=0, Y=30)
  display.println("HELLO!");

  // Push the buffer to the actual physical screen hardware
  display.display();
}

//displays text on oled
void displayText(const char* text) {
  display.clearDisplay();             // 1. Wipe the old text away
  display.setTextSize(1);             // 2. Set font size
  display.setTextColor(SH110X_WHITE); // 3. Set text color
  display.setCursor(0, 20);           // 4. Position text in the center-ish of the screen
  display.println(text);               // 5. Print the unique message
  display.display();                  // 6. Physically push it to the OLED glass
}

//scan and store the mp3 files in a vector
void scanCard() {
  music.clear();

  File root = SD.open("/");
  if (!root) {
    Serial.println("unable to open root");
    return;
  }

  File file = root.openNextFile();
  while (file) {
    if (!file.isDirectory()){
      String fileName = file.name();

      if (fileName.endsWith(".mp3")) {
        Serial.println("found - ");
        Serial.println(fileName);
        Serial.println("\n");
        music.push_back(fileName);
      }
    }

    file = root.openNextFile();
  }

  root.close();
  Serial.println("Scan Completed found: ");
  Serial.println(music.size());
  Serial.println("files \n");
}