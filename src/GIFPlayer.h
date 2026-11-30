//
// GIF Player
// A helper class to play GIF Animations on ESP32 MCUs
// Written by Larry Bank (bitbank@pobox.com)
//
// Although it is possible to display GIF animations using less memory,
// the results can be slow and/or have incorrect colors. This code
// allocates 3 x W x H bytes (an 8-bit and RGB565 canvas) to
// play all GIF animations successfully. The memory MUST come from PSRAM
// 
// Copyright 2025 BitBank Software, Inc. All Rights Reserved.
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//    http://www.apache.org/licenses/LICENSE-2.0
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//===========================================================================
#include "AnimatedGIF.h"
// Supports 1-bit animations too
#ifndef __ONEBITDISPLAY__
#include <bb_spi_lcd.h>
#endif
#ifndef __MEM_ONLY__
#include <SD.h>
#ifdef ARDUINO_ARCH_ESP32
#include "FS.h"
#include <LittleFS.h>
#endif // ESP32
#endif // __MEM_ONLY__

// To ask the player to center the frame
#define GIF_CENTER -2
#ifdef __ONEBITDISPLAY__
static ONE_BIT_DISPLAY *_pLCD;
#else
static BB_SPI_LCD *_pLCD;
#endif
static int _x, _y;

class GIFPlayer
{
  public:
#ifdef __ONEBITDISPLAY__
    int openData(ONE_BIT_DISPLAY *pLCD, const void *pData, int iDataSize);
    int openSD(ONE_BIT_DISPLAY *pLCD, const char *fname);
#ifdef ARDUINO_ARCH_ESP32
    int openLFS(ONE_BIT_DISPLAY *pLCD, const char *fname);
#endif // ESP32
#else
    int openData(BB_SPI_LCD *pLCD, const void *pData, int iDataSize);
    int openSD(BB_SPI_LCD *pLCD, const char *fname);
#ifdef ARDUINO_ARCH_ESP32
    int openLFS(BB_SPI_LCD *pLCD, const char *fname);
#endif // ESP32
#endif
    int getInfo(int *width, int *height);
    int play(int x, int y, bool bDelay);
    void close();
protected:
    uint8_t *_pTurboBuffer;
    AnimatedGIF _gif;
};

static void * gifOpenSD(const char *filename, int32_t *size) {
#ifndef __MEM_ONLY__
  static File myfile;
  myfile = SD.open(filename);
  if (myfile) {
      *size = myfile.size();
      return &myfile;
  }
#endif
  return NULL;
}
#ifdef ARDUINO_ARCH_ESP32
static void * gifOpenLFS(const char *filename, int32_t *size) {
#ifndef __MEM_ONLY__
  static File myfile;
  myfile = LittleFS.open(filename, FILE_READ);
  if (myfile) {
      *size = myfile.size();
      return &myfile;
  }
#endif
  return NULL;
}
#endif // ESP32

static void gifClose(void *handle) {
#ifndef __MEM_ONLY__
  File *pFile = (File *)handle;
  if (pFile) pFile->close();
#endif
}
static int32_t gifRead(GIFFILE *handle, uint8_t *buffer, int32_t length) {
#ifdef __MEM_ONLY__
    int32_t iBytesRead = 0;
#else
    int32_t iBytesRead = length;
    File *f = static_cast<File *>(handle->fHandle);
    // Note: If you read a file all the way to the last byte, seek() stops working
    if ((handle->iSize - handle->iPos) < length)
       iBytesRead = handle->iSize - handle->iPos - 1; // <-- ugly work-around
    if (iBytesRead <= 0)
       return 0;
    iBytesRead = (int32_t)f->read(buffer, iBytesRead);
    handle->iPos = f->position();
#endif
    return iBytesRead;
}
static int32_t gifSeek(GIFFILE *handle, int32_t iPosition) {
#ifdef __MEM_ONLY__
  return 0;
#else
  File *f = static_cast<File *>(handle->fHandle);
  f->seek(iPosition);
  handle->iPos = (int32_t)f->position();
  return handle->iPos;
#endif
}

// Class implementation
#ifdef __ONEBITDISPLAY__
int GIFPlayer::openData(ONE_BIT_DISPLAY *pLCD, const void *pData, int iDataSize)
{
    int w, h, rc;
    void *pBuf;
    _gif.begin(GIF_PALETTE_1BPP_OLED);
    if (_gif.open((uint8_t *)pData, iDataSize, NULL)) {
        w = _gif.getCanvasWidth();
        h =  _gif.getCanvasHeight();
        pBuf = malloc((w * h) + ((w*h)/8));
        if (!pBuf) {
            return GIF_ERROR_MEMORY;
        }
        _gif.setFrameBuf(pBuf);
        _gif.setDrawType(GIF_DRAW_COOKED);
    } else {
        return GIF_FILE_NOT_OPEN;
    }
    _pLCD = pLCD;
    return GIF_SUCCESS;
} /* openData() */

int GIFPlayer::openSD(ONE_BIT_DISPLAY *pLCD, const char *fname)
{
    int w, h, rc;
    void *pBuf;
    _gif.begin(GIF_PALETTE_1BPP_OLED);
    if (_gif.open(fname, gifOpenSD, gifClose, gifRead, gifSeek, NULL)) {
        w = _gif.getCanvasWidth();
        h =  _gif.getCanvasHeight();
        pBuf = malloc((w * h) + ((w*h)/8));
        if (!pBuf) {
            _gif.close();
            return GIF_ERROR_MEMORY;
        }
        _gif.setFrameBuf(pBuf);
        _gif.setDrawType(GIF_DRAW_COOKED);
    }
    _pLCD = pLCD;
    return GIF_SUCCESS;
} /* openSD() */

#ifdef ARDUINO_ARCH_ESP32
int GIFPlayer::openLFS(ONE_BIT_DISPLAY *pLCD, const char *fname)
{
    int w, h, rc;
    void *pBuf;
    if (!LittleFS.begin(false)) {
        return GIF_FILE_NOT_OPEN;
    }
    _gif.begin(GIF_PALETTE_1BPP_OLED);
    if (_gif.open(fname, gifOpenLFS, gifClose, gifRead, gifSeek, NULL)) {
        w = _gif.getCanvasWidth();
        h =  _gif.getCanvasHeight();
        pBuf = malloc((w * h) + ((w*h)/8));
        if (!pBuf) {
            _gif.close();
            return GIF_ERROR_MEMORY;
        }
        _gif.setFrameBuf(pBuf);
        _gif.setDrawType(GIF_DRAW_COOKED);
    }
    _pLCD = pLCD;
    return GIF_SUCCESS;
} /* openLFS() */
#endif // ESP32
#else
int GIFPlayer::openData(BB_SPI_LCD *pLCD, const void *pData, int iDataSize)
{
    int rc;
    void *pBuf;
    _gif.begin(GIF_PALETTE_RGB565_BE);
    if (_gif.open((uint8_t *)pData, iDataSize, NULL)) {
// If the device has PSRAM, use it to enable TURBO mode
        if (psramFound()) {
            _pTurboBuffer = (uint8_t *)heap_caps_aligned_alloc(16, TURBO_BUFFER_SIZE + (_gif.getCanvasWidth() * _gif.getCanvasHeight()), /*MALLOC_CAP_8BIT*/ MALLOC_CAP_SPIRAM);
            _gif.setTurboBuf(_pTurboBuffer);
            pBuf = heap_caps_aligned_alloc(16, _gif.getCanvasWidth() * _gif.getCanvasHeight() * 3, /*MALLOC_CAP_8BIT*/ MALLOC_CAP_SPIRAM);
            _gif.setFrameBuf(pBuf);
        } else { // just allocate a normal framebuffer
            _pTurboBuffer = nullptr;
            pBuf = ps_malloc(_gif.getCanvasWidth() * _gif.getCanvasHeight() * 3);
            if (!pBuf) {
                return GIF_ERROR_MEMORY;
            }
            _gif.setFrameBuf(pBuf);
        } // has PSRAM
        _gif.setDrawType(GIF_DRAW_COOKED);
    } else {
        return GIF_FILE_NOT_OPEN;
    }
    _pLCD = pLCD;
    return GIF_SUCCESS;
} /* openData() */

int GIFPlayer::openSD(BB_SPI_LCD *pLCD, const char *fname)
{
    int rc;
    void *pBuf;
    _gif.begin(GIF_PALETTE_RGB565_BE);
    if (_gif.open(fname, gifOpenSD, gifClose, gifRead, gifSeek, NULL)) {
        pBuf = ps_malloc(_gif.getCanvasWidth() * _gif.getCanvasHeight()*3);
        if (!pBuf) {
            _gif.close();
            return GIF_ERROR_MEMORY;
        }
        _gif.setFrameBuf(pBuf);
        _gif.setDrawType(GIF_DRAW_COOKED);
    }
    _pLCD = pLCD;
    return GIF_SUCCESS;
} /* openSD() */

#ifdef ARDUINO_ARCH_ESP32
int GIFPlayer::openLFS(BB_SPI_LCD *pLCD, const char *fname)
{
    int rc;
    void *pBuf;
    if (!LittleFS.begin(false)) {
        return GIF_FILE_NOT_OPEN;
    }
    _gif.begin(GIF_PALETTE_RGB565_BE);
    if (_gif.open(fname, gifOpenLFS, gifClose, gifRead, gifSeek, NULL)) {
        pBuf = ps_malloc(_gif.getCanvasWidth() * _gif.getCanvasHeight() * 3);
        if (!pBuf) {
            _gif.close();
            return GIF_ERROR_MEMORY;
        }
        _gif.setFrameBuf(pBuf);
        _gif.setDrawType(GIF_DRAW_COOKED);
    }
    _pLCD = pLCD;
    return GIF_SUCCESS;
} /* openLFS() */
#endif // ESP32
#endif // bb_spi_lcd vs OneBitDisplay

int GIFPlayer::getInfo(int *width, int *height)
{
    if (_pLCD) { // initialized successfully?
        if (width) *width = _gif.getCanvasWidth();
        if (height) *height = _gif.getCanvasHeight();
        return GIF_SUCCESS;
    } else {
        return GIF_INVALID_PARAMETER;
    }
} /* getInfo() */

int GIFPlayer::play(int x, int y, bool bDelay)
{
    int rc, ty, cw, ch, w, h;
    int iX, iY;
#ifdef __ONEBITDISPLAY__
    uint8_t *d, *pPixels;
#else
    uint16_t *pPixels;
#endif
    if (x == GIF_CENTER) {
        x = (_pLCD->width() - _gif.getCanvasWidth())/2;
        if (x < 0) x = 0;
    }
    if (y == GIF_CENTER) {
        y = (_pLCD->height() - _gif.getCanvasHeight())/2;
        if (y < 0) y = 0;
    }
    _x = x; _y = y;
    cw = _gif.getCanvasWidth();
    ch = _gif.getCanvasHeight();
    w = _gif.getFrameWidth();
    h = _gif.getFrameHeight();
    iX = _gif.getFrameXOff();
    iY = _gif.getFrameYOff();
    rc = _gif.playFrame(bDelay, NULL);
    if (!rc) _gif.reset(); // loop forever
    // Update the display with the new pixels
#ifdef __ONEBITDISPLAY__
    pPixels = (uint8_t *)(_gif.getFrameBuf() + (cw * ch));
    d = (uint8_t *)_pLCD->getBuffer();
    d += x + ((y/8) * _pLCD->width());
    for (int ty=0; ty<h+7; ty+=8) {
        memcpy(d, pPixels, cw);
        d += _pLCD->width(); // columns = bytes per row
        pPixels += cw; // source pitch = canvas width
    }
    _pLCD->display();
#else
    _pLCD->setAddrWindow(_x + iX, _y + iY, w, h);
        pPixels = (uint16_t *)(_gif.getFrameBuf() + (cw * ch)); // cooked pixels start here
        pPixels += iX + (iY * cw);
        // the frame is a sub-region of the canvas, so we can't push
        // the pixels in one shot
        for (ty = 0; ty < h; ty++) {
            _pLCD->pushPixels(pPixels, w);
            pPixels += cw; // canvas width to the next line
        } // for y
#endif
    return rc;
} /* play() */

void GIFPlayer::close()
{
    free(_gif.getFrameBuf());
    if (_pTurboBuffer) {
        free(_pTurboBuffer);
        _pTurboBuffer = nullptr;
    }
    _gif.close();
} /* close() */
