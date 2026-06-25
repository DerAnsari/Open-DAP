#define ILI9341_DRIVER

#define TFT_MOSI 11
#define TFT_MISO -1
#define TFT_SCLK 12

#define TFT_CS   40
#define TFT_DC   15
#define TFT_RST  38

#define TFT_BL   39
#define TFT_BACKLIGHT_ON HIGH

#define LOAD_GLCD
#define LOAD_FONT2

#define SPI_FREQUENCY      27000000
#define SPI_READ_FREQUENCY 20000000