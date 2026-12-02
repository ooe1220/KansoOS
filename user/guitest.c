#include "lib/gfx.h"

// Adding more functions triggers exception 6.
int main(void)
{
    /* Clear the background to black. */
    g_rect(0, 0, FB_WIDTH, FB_HEIGHT, COLOR_BLACK);

    /* Border: green rectangle */
    g_rect(20, 20, FB_WIDTH - 40, FB_HEIGHT - 40, COLOR_GREEN);

    /* Diagonal: red */
    g_line(20, 20, FB_WIDTH - 20, FB_HEIGHT - 20, COLOR_RED);

    /* Opposite diagonal: blue */
    g_line(FB_WIDTH - 20, 20, 20, FB_HEIGHT - 20, COLOR_BLUE);

    /* Cross: white */
    g_line(FB_WIDTH / 2, 0, FB_WIDTH / 2, FB_HEIGHT, COLOR_WHITE);

    /* Draw a single test pixel. */
    g_pixel(FB_WIDTH / 2, FB_HEIGHT / 2, COLOR_WHITE);

    g_flip();  // Present the frame.

    // Delay
//    for (volatile uint32_t i = 0; i < 400000000; i++)
//        asm volatile("nop");

    write("Press any key...\n");
    getchar();

    // Clear the screen to the background color before exiting.
    g_rect(0, 0, FB_WIDTH, FB_HEIGHT, BG_COLOR);
    g_flip(); 

    return 0;
    //for (;;) asm volatile("hlt");
}