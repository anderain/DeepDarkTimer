#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/*
 * HAL — the only platform dependency of the app layer.
 *
 * Screen: landscape 320 x 180 square logical pixels.  Each logical pixel
 * is a 3 x 3 block on the 960 x 540 PaperS3 panel.
 *
 * App framebuffer (owned by the app, presented verbatim):
 *   2bpp, MSB-first, 4 pixels per byte, row-major, APP_PITCH per row.
 *   Size: 320 px * 2 bit = 80 bytes — exactly byte aligned, no padding.
 *
 * Colours:
 *   0 = white          1 = light grey (1/3 dark subpixels)
 *   2 = dark grey      3 = black
 *
 * Panel edge note: the MSG video pipeline loses the last two physical
 * scan lines, so in this landscape orientation the bottom two logical
 * rows (y = 178..179) are not reliable.  Keep content inside y <= 177.
 */

#define HAL_W        320
#define HAL_H        180
#define APP_PITCH    80                     /* bytes per row        */
#define APP_FB_SIZE (APP_PITCH * HAL_H)     /* 14400 bytes          */

#define COL_WHITE       0
#define COL_GREY_LIGHT  1
#define COL_GREY_DARK   2
#define COL_BLACK       3

/* Bring the platform up (display, touch, sound). */
void hal_init(void);

/* Push the framebuffer to the display.  Blocks until the next frame
 * boundary (~57 fps) — the natural frame pacer for the app loop. */
void hal_present(const uint8_t *fb);

/* Current touch state in logical coordinates.  Returns true while a
 * finger (or host mouse button) is down; x/y are only written then. */
bool hal_touch_read(int *x, int *y);

/* Monotonic milliseconds. */
uint32_t hal_ticks_ms(void);

/* True when the host asks to shut down (SDL: ESC / window close).
 * Always false on the firmware. */
bool hal_quit(void);

/* Force a full-panel refresh (e-ink ghosting clear).  May take a few
 * hundred milliseconds; the app redraws the screen afterwards. */
void hal_full_refresh(void);

/* Short tone on the M5PaperS3 buzzer (GPIO21).  Firmware: LEDC square
 * wave for `duration_ms`, stopped by a one-shot timer (non-blocking);
 * SDL: no-op.  `hal_beep_stop()` silences it early. */
void hal_beep_tone(uint32_t freq_hz, uint32_t duration_ms);
void hal_beep_stop(void);

/* ── Persistent storage ───────────────────────────────────────────────────
 * The firmware maps `name` to the SD-card root ("/sdcard/<name>"); the
 * host build maps it to a local file.  `read` fills the whole file into
 * `buf`, NUL-terminates it and excludes the terminator from *out_len.
 * The data is binary-safe: use *out_len, never strlen(). */

typedef enum {
    HAL_STORAGE_OK = 0,
    HAL_STORAGE_NO_MEDIA,   /* no card / mount failed */
    HAL_STORAGE_NOT_FOUND,  /* file does not exist */
    HAL_STORAGE_TOO_LARGE,  /* file does not fit in `cap` */
    HAL_STORAGE_IO_ERROR,
} hal_storage_result_t;

hal_storage_result_t hal_storage_read(const char *name, void *buf,
                                      size_t cap, size_t *out_len);

/* Write `len` bytes to `name`, replacing any existing file.  The firmware
 * maps it to "/sdcard/<name>"; the host build maps it to the device
 * directory.  Missing media is reported, not fatal. */
hal_storage_result_t hal_storage_write(const char *name, const void *buf,
                                       size_t len);

/* Powered-off state.  Firmware: release the panel rails and enter deep
 * sleep (the e-ink placard stays visible; the power button is a reset, so
 * it reboots).  SDL: quits the app.  Never returns on the firmware. */
void hal_power_off(void);

/* Application entry point, implemented by the app layer and called by
 * each platform's main once the HAL is up.  Does not return on the
 * firmware; returns on the host after hal_quit(). */
void app_run(void);
