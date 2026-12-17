//
// AnimatedGIF performance test
// written by Larry Bank
// 11/30/2026
//

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <AnimatedGIF.h>
AnimatedGIF gif;

#define PIXEL_TYPE LITTLE_ENDIAN_PIXELS
#define BITS_PER_PIXEL 16

int MilliTime()
{
int iTime;
struct timespec res;

    clock_gettime(CLOCK_MONOTONIC, &res);
    iTime = 1000*res.tv_sec + res.tv_nsec/1000000;

    return iTime;
} /* MilliTime() */

int main(int argc, char *argv[])
{
    int rc, w, h;
    uint64_t u64;
    uint8_t *pFrameBuf; // GIF 8-bit and 16-bit combined frame buffer
    int iCount = 1;
    int iFrame, iTime, iTurboTime;

    if (argc != 2 && argc != 3) {
        printf("GIF performance test\nUsage: perf_test <filename> <optional iterations>\nex: ./perf_test myanim.gif 1000\n");
        return -1;
    }
    if (argc == 3)  {
	    iCount = atoi(argv[2]);
    }
    printf("GIF performance test on %s for %d iterations\n", argv[1], iCount);
    printf("Running on a %d bit processor\n", REGISTER_WIDTH);
    gif.begin(PIXEL_TYPE);
    rc = gif.open(argv[1], NULL);
    if (!rc) {
    	printf("Error opening %s = %d\n", argv[1], gif.getLastError());
    	return -1;
    }
    w = gif.getCanvasWidth(); h = gif.getCanvasHeight();
    printf("Opened %d x %d GIF file\n", w, h); 
    pFrameBuf = (uint8_t *)malloc(w * h * ((BITS_PER_PIXEL/8)+1)); // 8-bit frame + 16-bit or 32-bit frame
    gif.setFrameBuf(pFrameBuf);
    gif.setDrawType(GIF_DRAW_COOKED);

    // Normal mode test
    iTime = MilliTime();
    u64 = 0;
    for (int i=0; i<iCount; i++) {
	iFrame = 0;
        while (gif.playFrame(false, &rc, NULL)) {
            iFrame++;
            u64 += (gif.getFrameWidth() * gif.getFrameHeight()); // add pixel count
        }
        gif.reset();
    } // for i
    iTime = MilliTime() - iTime;
    printf("%d frames (%d iterations) decoded in %d milliseconds\n", iFrame, iCount, iTime);
    u64 = (u64 * 1000)/(uint64_t)iTime;
    printf("An average of %lu RGB565 pixels per second in standard mode\n", u64);
    // Now test turbo mode
    gif.allocTurboBuf();
    iTurboTime = MilliTime();
    u64 = 0;
    for (int i=0; i<iCount; i++) {
        iFrame = 0;
        while (gif.playFrame(false, &rc, NULL)) {
            iFrame++;
            u64 += (gif.getFrameWidth() * gif.getFrameHeight());
        }
        gif.reset();
    } // for i
    iTurboTime = MilliTime() - iTurboTime;
    printf("%d frames (%d iterations) decoded in %d milliseconds in turbo mode\n", iFrame, iCount, iTurboTime);
    printf("Turbo mode decodes %.2f times faster than normal mode for this GIF file\n", (float)iTime / (float)iTurboTime);
    u64 = (u64 * 1000)/(uint64_t)iTurboTime;
    printf("An average of %lu RGB565 pixels per second in turbo mode\n", u64);
    
    return EXIT_SUCCESS;
} /* main() */
