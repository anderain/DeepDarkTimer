/*
 * hal_esp — ESP32-S3 / M5Stack PaperS3 HAL implementation.
 *
 * Landscape 320 x 180 app framebuffer → MSG 960 x 180 1bpp video canvas
 * (3 horizontal subpixels per app pixel; the panel repeats each canvas
 * row three times, giving 960 x 540 physical pixels).
 *
 * App pixel (x, y) with colour c maps to canvas
 *     row = y, cols 3x .. 3x+2
 * where the first c of the three subpixels are driven black.  The panel
 * edge quirk (last two video rows are weak) is therefore on the bottom
 * of the landscape screen; keep UI content at y <= 177.
 *
 * full_refresh(): must use VIDEO-mode frames (msg_flip + memset), like
 * paperboy's ui_clear_ghosting().  msg_display_image() (image mode)
 * bypasses the video dithering state machine (msg.c statebuf), so
 * resuming video afterwards NOPs every pixel whose stale state already
 * matches the target.  Image mode is only safe at boot, before video
 * mode ever runs.
 */

#include <string.h>

#include "hal.h"
#include "msg/msg.h"
#include "touch.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"

static const char *TAG = "hal-esp";

static uint8_t *s_back;   /* current MSG back-buffer */

void hal_full_refresh(void)
{
    /* e-ink ghosting clear, same mechanism as paperboy's
     * ui_clear_ghosting(): 5 all-black then 5 all-white VIDEO frames
     * submitted through msg_flip(). */
    uint8_t *vb = msg_flip();

    for (int i = 0; i < 5; i++) {
        memset(vb, 0x00, EPD_VIDEO_FB_SIZE);
        vb = msg_flip();
    }
    for (int i = 0; i < 5; i++) {
        memset(vb, 0xFF, EPD_VIDEO_FB_SIZE);
        vb = msg_flip();
    }

    s_back = vb;
}

/* ── Touch beep (M5PaperS3 passive buzzer, GPIO21) ────────────────────────
 * Same drive scheme as paperboy's audio_poly_pwm: LEDC square wave, 50%
 * duty.  A short fixed-frequency tone is enough for UI feedback. */

#define BEEP_GPIO        21
#define BEEP_FREQ_HZ     2000
#define BEEP_MS          25
#define BEEP_DUTY_HALF   (1u << 11)   /* 50% of the 12-bit range */

static bool s_beep_ready;
static esp_timer_handle_t s_beep_timer;

/* esp_timer one-shot callback: stop the tone without blocking the caller. */
static void beep_stop(void *arg)
{
    (void)arg;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static void beep_init(void)
{
    ledc_timer_config_t tcfg = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .timer_num       = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_12_BIT,
        .freq_hz         = BEEP_FREQ_HZ,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    if (ledc_timer_config(&tcfg) != ESP_OK) {
        ESP_LOGW(TAG, "beep timer init failed");
        return;
    }

    ledc_channel_config_t ccfg = {
        .gpio_num   = BEEP_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel    = LEDC_CHANNEL_0,
        .intr_type  = LEDC_INTR_DISABLE,
        .timer_sel  = LEDC_TIMER_0,
        .duty       = 0,
        .hpoint     = 0,
    };
    s_beep_ready = (ledc_channel_config(&ccfg) == ESP_OK);
    if (!s_beep_ready) {
        ESP_LOGW(TAG, "beep channel init failed");
        return;
    }

    const esp_timer_create_args_t targs = {
        .callback = beep_stop,
        .name     = "beep_stop",
    };
    if (esp_timer_create(&targs, &s_beep_timer) != ESP_OK) {
        s_beep_timer = NULL;
        ESP_LOGW(TAG, "beep timer create failed");
    }
}

void hal_beep_stop(void)
{
    if (!s_beep_ready) {
        return;
    }
    if (s_beep_timer != NULL) {
        esp_timer_stop(s_beep_timer);
    }
    beep_stop(NULL);
}

void hal_beep_tone(uint32_t freq_hz, uint32_t duration_ms)
{
    if (!s_beep_ready || duration_ms == 0) {
        return;
    }
    if (freq_hz < 100) {
        freq_hz = 100;
    }
    if (s_beep_timer != NULL) {
        esp_timer_stop(s_beep_timer);
    }
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, BEEP_DUTY_HALF);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    if (s_beep_timer != NULL) {
        esp_timer_start_once(s_beep_timer, (uint64_t)duration_ms * 1000u);
    } else {
        beep_stop(NULL);
    }
}

void hal_power_off(void)
{
    /* The e-ink image is bistable: release the panel rails, then sleep
     * (GPIOs drop, the placard stays on screen).  The power button is a
     * reset, so pressing it reboots the firmware. */
    msg_power_down();
    esp_deep_sleep_start();
}

void hal_init(void)
{
    /* Display + touch bring-up (touch is non-fatal if absent). */
    msg_init();
    msg_start();
    tp_init();
    beep_init();

    /* Condition the panel and establish a white background:
     * one full-black push followed by one full-white push. */
    uint8_t *clear_fb = (uint8_t *)heap_caps_calloc(1, EPD_FB_SIZE,
                                                    MALLOC_CAP_INTERNAL);
    if (clear_fb != NULL) {
        memset(clear_fb, 0xFF, EPD_FB_SIZE);
        msg_display_image(clear_fb, false);   /* drive everything black */
        vTaskDelay(pdMS_TO_TICKS(600));
        msg_display_image(clear_fb, true);    /* drive everything white */
        vTaskDelay(pdMS_TO_TICKS(600));
        heap_caps_free(clear_fb);
    } else {
        ESP_LOGW(TAG, "boot clear buffer allocation failed, "
                 "skipping panel conditioning");
    }

    msg_enable_video(true);
    s_back = msg_flip();
}

void hal_present(const uint8_t *fb)
{
    /* 2bpp landscape app fb → 1bpp MSG canvas (see file header). */
    const int canvas_pitch = EPD_VIDEO_WIDTH / 8;   /* 120 bytes */

    for (int y = 0; y < HAL_H; y++) {
        uint8_t *crow = &s_back[(size_t)y * canvas_pitch];
        const int row_base = y * APP_PITCH;

        for (int x = 0; x < HAL_W; x++) {
            const int shift = 6 - 2 * (x & 3);
            const int c = (fb[row_base + (x >> 2)] >> shift) & 0x3;
            const int col = 3 * x;

            for (int i = 0; i < 3; i++) {
                const int cc = col + i;
                uint8_t *p    = &crow[cc >> 3];
                uint8_t  mask = (uint8_t)(0x80u >> (cc & 7));
                if (i < c) {
                    *p |= mask;
                } else {
                    *p &= (uint8_t)~mask;
                }
            }
        }
    }

    /* Submit at the next VSYNC (~57 fps), get a fresh back-buffer. */
    s_back = msg_flip();
}

bool hal_touch_read(int *x, int *y)
{
    const tp_point_t tp = tp_read_point();
    if (!tp.touched) {
        return false;
    }

    int sx, sy;
    tp_map_screen(tp.raw_x, tp.raw_y, &sx, &sy);

    int lx = sx / 3;
    int ly = sy / 3;
    if (lx < 0) {
        lx = 0;
    } else if (lx >= HAL_W) {
        lx = HAL_W - 1;
    }
    if (ly < 0) {
        ly = 0;
    } else if (ly >= HAL_H) {
        ly = HAL_H - 1;
    }

    *x = lx;
    *y = ly;
    return true;
}

uint32_t hal_ticks_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

bool hal_quit(void)
{
    return false;   /* firmware never quits */
}
