/*
 * hal_sdl — host PC HAL implementation (SDL2).
 *
 * Shows the landscape 320 x 180 app screen in a 960 x 540 window
 * (3x integer scale, same proportions as the PaperS3 panel).  The mouse
 * stands in for the touchscreen: press and drag = touch and drag.
 *
 * Colours are maximum-contrast by design (no e-ink tint): pure white,
 * pure black, and the two exact grey fractions the firmware drives
 * (1/3 and 2/3 dark).
 *
 * Controls:
 *   ESC / window close : quit (hal_quit() → app_run returns)
 *   Mouse              : touch and drag
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>

#include "SDL.h"

#include "hal.h"

#define SCALE     3
#define WINDOW_W  (HAL_W * SCALE)   /* 960 */
#define WINDOW_H  (HAL_H * SCALE)   /* 540 */

/* 0 = white, 1 = light grey (1/3 dark), 2 = dark grey (2/3 dark),
 * 3 = black.  Matches the subpixel fractions driven by hal_esp. */
static const uint32_t s_palette[4] = {
    0xFFFFFFFFu,   /* 0 white      */
    0xFF555555u,   /* 1 light grey */
    0xFFAAAAAAu,   /* 2 dark grey  */
    0xFF000000u,   /* 3 black      */
};

static SDL_Window   *s_win;
static SDL_Renderer *s_rend;
static SDL_Texture  *s_tex;
static uint32_t     *s_screen;        /* WINDOW_W x WINDOW_H ARGB8888 */

static bool     s_quit;
static bool     s_touch;
static int      s_touch_x, s_touch_y;

static uint32_t s_last_present;
static uint32_t s_title_frames;
static uint32_t s_title_start;

/* ── Event pumping / touch translation ──────────────────────────────────── */

static void pump_events(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            s_quit = true;
            break;

        case SDL_KEYDOWN:
            if (e.key.keysym.sym == SDLK_ESCAPE) {
                s_quit = true;
            }
            break;

        case SDL_MOUSEBUTTONDOWN:
            if (e.button.button == SDL_BUTTON_LEFT) {
                s_touch = true;
                s_touch_x = e.button.x / SCALE;
                s_touch_y = e.button.y / SCALE;
            }
            break;

        case SDL_MOUSEMOTION:
            if (e.motion.state & SDL_BUTTON_LMASK) {
                s_touch_x = e.motion.x / SCALE;
                s_touch_y = e.motion.y / SCALE;
            }
            break;

        case SDL_MOUSEBUTTONUP:
            if (e.button.button == SDL_BUTTON_LEFT) {
                s_touch = false;
            }
            break;

        default:
            break;
        }
    }
}

/* ── HAL implementation ─────────────────────────────────────────────────── */

void hal_init(void)
{
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        exit(1);
    }

    s_win = SDL_CreateWindow("DeepDarkTimer SDL  (ESC quit)",
                             SDL_WINDOWPOS_CENTERED,
                             SDL_WINDOWPOS_CENTERED,
                             WINDOW_W, WINDOW_H, 0);
    if (s_win == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        exit(1);
    }

    /* Software renderer: works everywhere. */
    s_rend = SDL_CreateRenderer(s_win, -1, SDL_RENDERER_SOFTWARE);
    s_tex = SDL_CreateTexture(s_rend, SDL_PIXELFORMAT_ARGB8888,
                              SDL_TEXTUREACCESS_STREAMING,
                              WINDOW_W, WINDOW_H);
    s_screen = (uint32_t *)malloc((size_t)WINDOW_W * WINDOW_H * 4);

    s_last_present = SDL_GetTicks();
    s_title_start = s_last_present;
}

void hal_present(const uint8_t *fb)
{
    pump_events();

    /* Compose the scaled screen: each 2bpp app pixel becomes a
     * 3x3 block of its palette colour. */
    for (int y = 0; y < HAL_H; y++) {
        const uint8_t *row = &fb[y * APP_PITCH];
        uint32_t *dst = &s_screen[(size_t)y * SCALE * WINDOW_W];

        for (int x = 0; x < HAL_W; x++) {
            const int c = (row[x >> 2] >> (6 - 2 * (x & 3))) & 0x3;
            const uint32_t col = s_palette[c];
            uint32_t *d = &dst[x * SCALE];
            for (int i = 0; i < SCALE; i++) {
                d[i] = col;
            }
        }
        for (int r = 1; r < SCALE; r++) {
            memcpy(&s_screen[((size_t)y * SCALE + r) * WINDOW_W],
                   dst, (size_t)WINDOW_W * 4);
        }
    }

    SDL_UpdateTexture(s_tex, NULL, s_screen, WINDOW_W * 4);
    SDL_RenderClear(s_rend);
    SDL_RenderCopy(s_rend, s_tex, NULL, NULL);
    SDL_RenderPresent(s_rend);

    /* Pace to the panel rate (~57 fps) like hal_esp's msg_flip(). */
    const uint32_t now = SDL_GetTicks();
    if (now - s_last_present < 17) {
        SDL_Delay(17 - (now - s_last_present));
    }
    s_last_present = SDL_GetTicks();

    /* FPS in the window title roughly once per second. */
    if (++s_title_frames >= 60) {
        char title[80];
        const uint32_t ms = s_last_present - s_title_start;
        if (ms > 0) {
            snprintf(title, sizeof(title),
                     "DeepDarkTimer SDL  %u fps  (ESC quit)",
                     (uint32_t)((uint64_t)s_title_frames * 1000 / ms));
            SDL_SetWindowTitle(s_win, title);
        }
        s_title_frames = 0;
        s_title_start = s_last_present;
    }
}

bool hal_touch_read(int *x, int *y)
{
    pump_events();

    if (!s_touch) {
        return false;
    }
    if (s_touch_x < 0)      s_touch_x = 0;
    if (s_touch_x >= HAL_W) s_touch_x = HAL_W - 1;
    if (s_touch_y < 0)      s_touch_y = 0;
    if (s_touch_y >= HAL_H) s_touch_y = HAL_H - 1;
    *x = s_touch_x;
    *y = s_touch_y;
    return true;
}

uint32_t hal_ticks_ms(void)
{
    return SDL_GetTicks();
}

bool hal_quit(void)
{
    return s_quit;
}

void hal_beep_tone(uint32_t freq_hz, uint32_t duration_ms)
{
    /* Host build: silent. */
    (void)freq_hz;
    (void)duration_ms;
}

void hal_beep_stop(void)
{
    /* Host build: silent. */
}

void hal_power_off(void)
{
    /* Host build: end the app. */
    s_quit = true;
}

/* Host stand-in for the SD card.
 *
 * DDT_SD_DIR (default ".") is the card root: the firmware reads
 * "/sdcard/dev.ddb", the host reads "<DDT_SD_DIR>/dev.ddb".  A missing
 * directory simulates "no card" (HAL_STORAGE_NO_MEDIA), a missing file
 * reports HAL_STORAGE_NOT_FOUND, so both launcher empty states can be tested. */
hal_storage_result_t hal_storage_read(const char *name, void *buf,
                                      size_t cap, size_t *out_len)
{
    const char *dir = getenv("DDT_SD_DIR");
    char path[512];
    struct stat st;
    FILE *f;
    long size;
    size_t rd;

    if (dir == NULL || dir[0] == '\0') {
        dir = ".";
    }
    if (buf == NULL || cap == 0 || name == NULL) {
        return HAL_STORAGE_IO_ERROR;
    }
    if (stat(dir, &st) != 0) {
        return HAL_STORAGE_NO_MEDIA;
    }

    const int n = snprintf(path, sizeof(path), "%s/%s", dir, name);
    if (n <= 0 || (size_t)n >= sizeof(path)) {
        return HAL_STORAGE_IO_ERROR;
    }

    f = fopen(path, "rb");
    if (f == NULL) {
        return HAL_STORAGE_NOT_FOUND;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return HAL_STORAGE_IO_ERROR;
    }
    size = ftell(f);
    if (size < 0) {
        fclose(f);
        return HAL_STORAGE_IO_ERROR;
    }
    if ((size_t)size >= cap) {
        fclose(f);
        return HAL_STORAGE_TOO_LARGE;
    }
    rewind(f);

    rd = fread(buf, 1, (size_t)size, f);
    if (fclose(f) != 0 || rd != (size_t)size) {
        return HAL_STORAGE_IO_ERROR;
    }

    ((char *)buf)[rd] = '\0';
    if (out_len != NULL) {
        *out_len = rd;
    }
    return HAL_STORAGE_OK;
}

hal_storage_result_t hal_storage_write(const char *name, const void *buf,
                                       size_t len)
{
    const char *dir = getenv("DDT_SD_DIR");
    char path[512];
    struct stat st;
    FILE *f;

    if (dir == NULL || dir[0] == '\0') {
        dir = ".";
    }
    if (name == NULL || (buf == NULL && len != 0)) {
        return HAL_STORAGE_IO_ERROR;
    }
    if (stat(dir, &st) != 0) {
        return HAL_STORAGE_NO_MEDIA;
    }

    const int n = snprintf(path, sizeof(path), "%s/%s", dir, name);
    if (n <= 0 || (size_t)n >= sizeof(path)) {
        return HAL_STORAGE_IO_ERROR;
    }

    f = fopen(path, "wb");
    if (f == NULL) {
        return HAL_STORAGE_IO_ERROR;
    }
    if (len != 0 && fwrite(buf, 1, len, f) != len) {
        fclose(f);
        return HAL_STORAGE_IO_ERROR;
    }
    if (fclose(f) != 0) {
        return HAL_STORAGE_IO_ERROR;
    }
    return HAL_STORAGE_OK;
}

void hal_full_refresh(void)
{
    /* Visual feedback: flash the window black then white. */
    const size_t n = (size_t)WINDOW_W * WINDOW_H;

    for (size_t i = 0; i < n; i++) {
        s_screen[i] = 0xFF000000u;
    }
    SDL_UpdateTexture(s_tex, NULL, s_screen, WINDOW_W * 4);
    SDL_RenderClear(s_rend);
    SDL_RenderCopy(s_rend, s_tex, NULL, NULL);
    SDL_RenderPresent(s_rend);
    SDL_Delay(120);

    for (size_t i = 0; i < n; i++) {
        s_screen[i] = 0xFFFFFFFFu;
    }
    SDL_UpdateTexture(s_tex, NULL, s_screen, WINDOW_W * 4);
    SDL_RenderClear(s_rend);
    SDL_RenderCopy(s_rend, s_tex, NULL, NULL);
    SDL_RenderPresent(s_rend);
    SDL_Delay(120);
}

int main(void)
{
    hal_init();
    app_run();

    SDL_DestroyTexture(s_tex);
    SDL_DestroyRenderer(s_rend);
    SDL_DestroyWindow(s_win);
    free(s_screen);
    SDL_Quit();
    return 0;
}
