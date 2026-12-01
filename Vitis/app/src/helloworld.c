#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "platform.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xtmrctr.h"
#include "image_data.h"

/* Define image dimensions: WIDTH (160), HEIGHT (120), and TOTAL_PIXELS. */
#define WIDTH        160
#define HEIGHT       120
#define TOTAL_PIXELS (WIDTH * HEIGHT)

/* Declare a zero-initialized global output buffer to hold the resulting image pixels (Sobel outputs). */
static uint8_t sobel_output[TOTAL_PIXELS] = {0};

#define TIMER_DEV_ID XPAR_TMRCTR_0_DEVICE_ID
XTmrCtr TimerInstance;

void sw_sobel() {
    /* Apply 3x3 Sobel on image_data.h data (x:WIDTH, y:HEIGHT)
     * Compute magnitude as (abs(gx) + abs(gy)) / 4 and clamp to 255. */
    for (int y = 1; y < HEIGHT - 1; y++) {
        for (int x = 1; x < WIDTH - 1; x++) {
            // 3x3 Neighborhood pixels from real_img_gray
            int p00 = real_img_gray[(y - 1) * WIDTH + (x - 1)];
            int p01 = real_img_gray[(y - 1) * WIDTH + x];
            int p02 = real_img_gray[(y - 1) * WIDTH + (x + 1)];

            int p10 = real_img_gray[y * WIDTH + (x - 1)];
            // p11 is the center pixel (weight 0 in both kernels)
            int p12 = real_img_gray[y * WIDTH + (x + 1)];

            int p20 = real_img_gray[(y + 1) * WIDTH + (x - 1)];
            int p21 = real_img_gray[(y + 1) * WIDTH + x];
            int p22 = real_img_gray[(y + 1) * WIDTH + (x + 1)];

            // Horizontal gradient (Gx):
            // [-1  0 +1]
            // [-2  0 +2]
            // [-1  0 +1]
            int gx = (-p00 + p02) + 2 * (-p10 + p12) + (-p20 + p22);

            // Vertical gradient (Gy):
            // [-1 -2 -1]
            // [ 0  0  0]
            // [+1 +2 +1]
            int gy = (-p00 - 2 * p01 - p02) + (p20 + 2 * p21 + p22);

            // Approximate gradient magnitude: (|Gx| + |Gy|) / 4
            int abs_gx = (gx < 0) ? -gx : gx;
            int abs_gy = (gy < 0) ? -gy : gy;
            int mag = (abs_gx + abs_gy) / 4;

            if (mag > 255) {
                mag = 255;
            }

            sobel_output[y * WIDTH + x] = (uint8_t)mag;
        }
    }
}

void send_image_over_uart() {
    /* Send Sobel data over UART using `xil_printf`:
     * Print "START_IMAGE\r\n", then each pixel ("%d\r\n") for TOTAL_PIXELS,
     * and finish with "END_IMAGE\r\n". */
    xil_printf("START_IMAGE\r\n");
    for (int i = 0; i < TOTAL_PIXELS; i++) {
        xil_printf("%d\r\n", sobel_output[i]);
    }
    xil_printf("END_IMAGE\r\n");
}

int main() {
    u32 t_start, t_end, sw_cycles;

    init_platform();

    if (XTmrCtr_Initialize(&TimerInstance, TIMER_DEV_ID) != XST_SUCCESS) {
        xil_printf("Timer Initialization Failed!\r\n");
        cleanup_platform();
        return -1;
    }

    /* Reset and start AXI Timer 0 */
    XTmrCtr_Reset(&TimerInstance, 0);
    XTmrCtr_Start(&TimerInstance, 0);
    t_start = XTmrCtr_GetValue(&TimerInstance, 0);

    /* Execute software Sobel edge detection */
    sw_sobel();

    t_end = XTmrCtr_GetValue(&TimerInstance, 0);
    XTmrCtr_Stop(&TimerInstance, 0);

    sw_cycles = t_end - t_start;
    xil_printf("Sobel execution cycles: %u\r\n", sw_cycles);

    /* Transmit the filtered image over UART to Python output script */
    // send_image_over_uart();

    cleanup_platform();
    return 0;
}
