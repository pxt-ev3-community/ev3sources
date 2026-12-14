/*
 * bootsplash - Early boot splash screen for EV3 1.10X (Extended)
 *
 * Renders the MINDSTORMS logo and "Starting <firmware version>" (derived
 * automatically from lms2012/source/lms2012.h) directly to /dev/fb0
 * (ST7586 178x128 monochrome framebuffer, 3 pixels per byte).
 */

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "lms2012.h"
#include "mindstorms.xbm"
#include "normal_font.xbm"

#define FB_DEVICE      "/dev/fb0"
#define LCD_ROW_BYTES  ((LCD_WIDTH + 7) >> 3)          /* 23 bytes */
#define FB_ROW_BYTES   ((LCD_WIDTH + 2) / 3)           /* 60 bytes */
#define FB_SIZE        (FB_ROW_BYTES * LCD_HEIGHT)     /* 7680 bytes */

#define FONT_WIDTH     8
#define FONT_HEIGHT    9
#define FONT_HORZ      16
#define FONT_FIRST     0x20
#define FONT_LAST      0x7F

static const uint8_t pixel_tab[8] = {
    0x00, /* 000 */
    0xE0, /* 001 */
    0x1C, /* 010 */
    0xFC, /* 011 */
    0x03, /* 100 */
    0xE3, /* 101 */
    0x1F, /* 110 */
    0xFF  /* 111 */
};

static void set_pixel(uint8_t *lcd, int x, int y)
{
    if (x >= 0 && x < LCD_WIDTH && y >= 0 && y < LCD_HEIGHT) {
        lcd[(x >> 3) + y * LCD_ROW_BYTES] |= (uint8_t)(1U << (x & 7));
    }
}

static void draw_xbm(uint8_t *lcd, int x0, int y0, int w, int h, const char *bits)
{
    int stride = (w + 7) >> 3;
    int x, y;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            uint8_t b = (uint8_t)bits[y * stride + (x >> 3)];
            if (b & (1U << (x & 7))) {
                set_pixel(lcd, x0 + x, y0 + y);
            }
        }
    }
}

static void draw_char(uint8_t *lcd, int x0, int y0, char ch)
{
    unsigned char uc = (unsigned char)ch;
    int idx, col, row, base, gx, gy;

    if (uc < FONT_FIRST || uc > FONT_LAST) {
        return;
    }

    idx  = uc - FONT_FIRST;
    col  = idx % FONT_HORZ;
    row  = idx / FONT_HORZ;
    base = row * FONT_HEIGHT * FONT_HORZ + col;

    for (gy = 0; gy < FONT_HEIGHT; gy++) {
        uint8_t b = (uint8_t)normal_font_bits[base + gy * FONT_HORZ];
        for (gx = 0; gx < FONT_WIDTH; gx++) {
            if (b & (1U << gx)) {
                set_pixel(lcd, x0 + gx, y0 + gy);
            }
        }
    }
}

static void draw_text_centered(uint8_t *lcd, int y0, const char *text)
{
    int len = (int)strlen(text);
    int x0  = (LCD_WIDTH - len * FONT_WIDTH) / 2;
    int i;

    for (i = 0; i < len; i++) {
        draw_char(lcd, x0 + i * FONT_WIDTH, y0, text[i]);
    }
}

static void convert_to_st7586(const uint8_t *lcd, uint8_t *fb)
{
    const uint8_t *src = lcd;
    uint8_t *dst = fb;
    int y, x;

    for (y = 0; y < LCD_HEIGHT; y++) {
        uint32_t pixels;

        for (x = 0; x < 7; x++) {
            pixels  = (uint32_t)src[0];
            pixels |= (uint32_t)src[1] << 8;
            pixels |= (uint32_t)src[2] << 16;
            src += 3;

            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
            *dst++ = pixel_tab[pixels & 0x07U];
        }

        pixels  = (uint32_t)src[0];
        pixels |= (uint32_t)src[1] << 8;
        src += 2;

        *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
        *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
        *dst++ = pixel_tab[pixels & 0x07U]; pixels >>= 3;
        *dst++ = pixel_tab[pixels & 0x07U];
    }
}

static void format_boot_text(char *buf, size_t buf_size)
{
#ifdef EXTENDEDREV
    snprintf(buf, buf_size, "Starting %4.2f%c%d", VERS, SPECIALVERS, EXTENDEDREV);
#else
    if (SPECIALVERS < '0') {
        snprintf(buf, buf_size, "Starting %4.2f", VERS);
    } else {
        snprintf(buf, buf_size, "Starting %4.2f%c", VERS, SPECIALVERS);
    }
#endif
}

int main(int argc, char **argv)
{
    uint8_t lcd[LCD_ROW_BYTES * LCD_HEIGHT];
    uint8_t fb[FB_SIZE];
    char text[32];
    const char *out_path = (argc > 1) ? argv[1] : FB_DEVICE;
    int fd;
    size_t written = 0;

    memset(lcd, 0, sizeof(lcd));

    /* Draw centered MINDSTORMS logo and "Starting <version>" text */
    draw_xbm(lcd, (LCD_WIDTH - mindstorms_width) / 2, 40,
             mindstorms_width, mindstorms_height, mindstorms_bits);

    format_boot_text(text, sizeof(text));
    draw_text_centered(lcd, 74, text);

    convert_to_st7586(lcd, fb);

    fd = open(out_path, (argc > 1) ? (O_WRONLY | O_CREAT | O_TRUNC) : O_WRONLY, 0644);
    if (fd < 0) {
        return 1;
    }

    while (written < sizeof(fb)) {
        ssize_t n = write(fd, fb + written, sizeof(fb) - written);
        if (n <= 0) {
            close(fd);
            return 1;
        }
        written += (size_t)n;
    }

    close(fd);
    return 0;
}
