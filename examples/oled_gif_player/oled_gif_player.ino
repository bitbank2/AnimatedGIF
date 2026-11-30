//
// Example to play GIF sequences on 1-bit OLED displays (e.g. SSD1306)
// The GIFPlayer class uses either bb_spi_lcd (color LCDs) or OneBitDisplay (1-bit LCD/OLED)
// to simplify using the AnimatedGIF library
//
#include "nyan_cat.h"
#include <OneBitDisplay.h>
#include <GIFPlayer.h> // must come AFTER the inclusion of the display library
#include <Wire.h>
GIFPlayer gp;
ONE_BIT_DISPLAY obd;
// Set these to the appropriate value for your board
#define SDA_PIN 7
#define SCL_PIN 6

void setup()
{
int rc, iFrame;

    Serial.begin(115200);
    delay(3000); // Allow time for CDC-UART to begin
    Serial.println("Starting");
    Wire.begin(SDA_PIN, SCL_PIN);
    obd.I2Cbegin(&Wire, OLED_128x64, 0x3c);
    obd.allocBuffer(); // The GIF player requires a local framebuffer (1K RAM in this case)
    rc = gp.openData(&obd, nyan_cat, sizeof(nyan_cat)); // Open static data in FLASH or RAM
    if (rc == GIF_SUCCESS) {
      for (int i=0; i<4; i++) { // It's a short sequence. Run it 4 times
        iFrame = 0;
        while (gp.play(0,0, true)) { // Set this parameter to false to let it run as fast as possible
          iFrame++;
      //    Serial.printf("Frame: %d\n", iFrame); // if you want to keep track of the frame number
        }
      }
    }
} /* setup() */

void loop()
{
 // nothing here
}