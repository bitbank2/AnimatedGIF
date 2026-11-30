//
// Embedded CPU benchmark test
// tests a real-world job (GIF animation)
// on various CPU types and speeds
//
// Needed to get the Serial class on Adafruit nRF52 boards
#ifdef ARDUINO_NRF52_ADAFRUIT 
#include "Adafruit_TinyUSB.h"
#endif
#include <AnimatedGIF.h>
#include "../test_images/badgers.h"
//
// Use this option if your MCU has enough RAM (additional 48K + the 8-bit uncompressed canvas size)
// It will usually result in a nearly 2X speedup compared to the traditional decoding method
// It accomplishes this by using the output frame as the diction (with some additional pointer tables)
//
// Be mindful on ESP32 targets - using malloc may give you a pointer into PSRAM depending on your setup.
// This can cause it to run much slower than the older decoding method.
//
AnimatedGIF gif;
uint8_t pTurboBuffer[TURBO_BUFFER_SIZE + 256 + (160 * 120)];

// Draw a line of image directly on the LCD
void GIFDraw(GIFDRAW *pDraw)
{
 // don't do anything here because we're measuring CPU work
 // not display update time
} /* GIFDraw() */

void setup() {
  Serial.begin(115200);
  delay(3000);
  gif.begin(BIG_ENDIAN_PIXELS);
}

void loop() {
long lTurboTime, lNormalTime;
int iFrames;
uint8_t *pFrameBuf;
char szTemp[128];

  Serial.println("\nGIF CPU speed benchmark");
  sprintf(szTemp, "This will compare GIF decoding with minimal RAM usage (%d bytes)\n", sizeof(GIFIMAGE));
  Serial.print(szTemp);
  sprintf(szTemp, "Versus using 'Turbo' mode which gains speed by using more RAM (additional %d bytes)\n", TURBO_BUFFER_SIZE);
  Serial.print(szTemp);
  if (gif.open((uint8_t *)badgers, sizeof(badgers), GIFDraw))
  {
    iFrames = 0;
    Serial.println("Successfully opened GIF, starting Turbo mode test...");
    sprintf(szTemp, "Decoding %d x %d animation from %d source bytes\n", gif.getCanvasWidth(), gif.getCanvasHeight(), sizeof(badgers));
    Serial.print(szTemp);
    gif.setDrawType(GIF_DRAW_COOKED);
    gif.setTurboBuf(pTurboBuffer);
    pFrameBuf = (uint8_t *)malloc(gif.getCanvasWidth() * gif.getCanvasHeight() * 3);
    gif.setFrameBuf(pFrameBuf);
    lTurboTime = micros();
    while (gif.playFrame(false, NULL))
    {
      iFrames++;
    }
    lTurboTime = micros() - lTurboTime;
    gif.close();
    gif.setTurboBuf(NULL);
    Serial.print("Turbo mode: Decoded ");
    Serial.print(iFrames, DEC);
    Serial.print(" frames in ");
    Serial.print((int)lTurboTime, DEC);
    Serial.println(" microseconds");
  }
  if (gif.open((uint8_t *)badgers, sizeof(badgers), GIFDraw))
  {
    iFrames = 0;
    Serial.println("Successfully opened GIF, starting normal mode test...");
    gif.setDrawType(GIF_DRAW_COOKED);
    gif.setFrameBuf(pFrameBuf);
    lNormalTime = micros();
    while (gif.playFrame(false, NULL))
    {
      iFrames++;
    }
    lNormalTime = micros() - lNormalTime;
    gif.close();
    Serial.print("Normal mode: Decoded ");
    Serial.print(iFrames, DEC);
    Serial.print(" frames in ");
    Serial.print((int)lNormalTime, DEC);
    Serial.println(" microseconds");
    free(pFrameBuf);
    sprintf(szTemp, "Turbo mode is %.2f times faster than normal mode", (float)lNormalTime / (float)lTurboTime);
    Serial.print(szTemp);
  }
  delay(10000);
}
