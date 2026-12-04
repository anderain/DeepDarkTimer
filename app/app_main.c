/*
 * app_main — launcher + developing timer.
 *
 * Boot: read ddt.cfg and dev.ddb from the SD root, then show the launcher.
 *   Header: black bar with DeepDarkTimer, white divider, Recipes + count.
 *   Left  : Add recipe (inert), Settings, Power off, EN/ZH-CN.
 *   Right : recipe list (Film + Developer), 4 per page, Edit (inert),
 *           Start, Prev/Next.  Only Start opens the timer page.
 * Timer : a top black bar holds Back and "Film / Developer"; Back returns
 *         to the launcher on release.
 * Settings: three on/off options; values are written to ddt.cfg when the
 *         user powers off.
 * Power-off: black-frame placard with "DeepDarkTimer" / "Powered Off",
 *         held on the panel before deep sleep.
 *
 * Chinese UI strings are glyph indices (i18n.c); ASCII data from the
 * file (film / developer names) is drawn with fusion_draw_text().
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ddb.h"
#include "ddt_cfg.h"
#include "fusion_text.h"
#include "gfx.h"
#include "hal.h"
#include "i18n.h"
#include "logo.h"
#include "tank_frames.h"

#define ROW_COUNT 5

#define RIGHT_X 316          /* right content edge */

/* ── timer layout ─────────────────────────────────────────────────────── */
#define ROW_Y0    38
#define ROW_STEP  20

#define LABEL_X   136
#define BAR_X     200
#define BAR_W     72
#define BAR_H     8
#define BAR_Y_OFF 2

#define TOP_X 4
#define TOP_Y 4
#define TOP_H 16
#define TITLE_X 56

#define TIMER_BTN_X 136
#define TIMER_BTN_Y 142
#define TIMER_BTN_W 124
#define RESET_BTN_X 264
#define RESET_BTN_W 48
#define BTN_H       20

#define BACK_X 4
#define BACK_Y TOP_Y
#define BACK_W 44
#define BACK_H TOP_H

#define ICON_X 0
#define ICON_Y 26

/* ── launcher layout ──────────────────────────────────────────────────── */
#define L_BTN_X   8
#define L_BTN_W   112
#define L_BTN_H   20

#define L_TITLE_BAR_Y 8
#define L_TITLE_BAR_H 18
#define L_TITLE_Y     (L_TITLE_BAR_Y + 2)
#define L_LOGO_Y      (L_TITLE_BAR_Y + (L_TITLE_BAR_H - LOGO_SM_H) / 2)
#define HEADER_DIV_X  120

#define L_ADD_Y      34
#define L_SETTINGS_Y 58
#define L_POWER_Y    82

#define L_LANG_Y   152
#define L_LANG_H   18
#define L_LANG_W   56
#define L_LANG_EN_X 8
#define L_LANG_ZH_X 64

#define R_LIST_X  132
#define R_TEXT_X  (R_LIST_X + 4)
#define R_LIST_Y  32
#define R_ROW_H   29
#define R_ROWS    4
#define R_EDIT_X  248
#define R_EDIT_W  30
#define R_START_X 282
#define R_START_W 34
#define R_ROW_BTN_H     16
/* Centre the buttons in the row above its separator line. */
#define R_ROW_CONTENT_H (R_ROW_H - 3)
#define R_ROW_BTN_Y_OFF ((R_ROW_CONTENT_H - R_ROW_BTN_H) / 2)
#define R_TEXT_X1 (R_EDIT_X - 4)
#define R_PAGER_Y 152
#define R_PAGER_H 18
#define R_PREV_X  R_LIST_X
#define R_PREV_W  56
#define R_NEXT_X  260
#define R_NEXT_W  56

/* ── settings layout ──────────────────────────────────────────────────── */
#define SET_ROW_Y0       44
#define SET_ROW_STEP     36
#define SET_ROW_H        32
#define SET_LABEL_X      24
#define SET_LABEL_Y_OFF  10
#define SET_TOGGLE_X     260
#define SET_TOGGLE_W     48
#define SET_TOGGLE_H     20
#define SET_TOGGLE_Y_OFF 6
#define SET_OPTION_COUNT 3

/* ── editor layout ────────────────────────────────────────────────────── */
#define ED_TAB_X    4
#define ED_TAB_W    92
#define ED_TAB_Y    24
#define ED_TAB_H    20
#define ED_TAB_COUNT 7

#define ED_X        100
#define ED_RIGHT    316

#define ED_INPUT_Y  24
#define ED_INPUT_H  18

#define ED_KB_COLS  12
#define ED_KB_ROWS  4
#define ED_KB_X     100
#define ED_KB_Y     48
#define ED_KB_KEY_W 17
#define ED_KB_KEY_H 18
#define ED_KB_GAP   1
#define ED_KB_ACTION_Y 126
#define ED_KB_ACTION_H 18
#define ED_KB_SPACE_X 100
#define ED_KB_SPACE_W 100
#define ED_KB_SHIFT_X 202
#define ED_KB_SHIFT_W 54
#define ED_KB_DEL_X   258
#define ED_KB_DEL_W   56

#define ED_STATUS_Y 152

#define ED_SAVE_X 272
#define ED_SAVE_W 44

#define TIME_COL0_X 122
#define TIME_COL1_X 216
#define TIME_COL_W  76
#define TIME_BTN_H  20
#define TIME_MINUS_Y 54
#define TIME_VALUE_Y 80
#define TIME_VALUE_H 30
#define TIME_PLUS_Y  116

#define ANIM_MS       960u
#define ANIM_FRAME_MS 80u

#define SND_SHAKE_HZ   800u
#define SND_SHAKE_MS   50u
#define SND_REMIND_HZ  1800u
#define SND_REMIND_MS  90u
#define SND_END_HZ     1000u
#define SND_END_MS     800u

enum {
    TIMER_IDLE = 0,
    TIMER_RUNNING,
    TIMER_PAUSED,
    TIMER_DONE,
};

enum {
    SCREEN_LAUNCHER = 0,
    SCREEN_TIMER,
    SCREEN_SETTINGS,
    SCREEN_EDITOR,
};

enum {
    LOAD_OK = 0,
    LOAD_NO_MEDIA,
    LOAD_NO_FILE,
};

enum {
    BTN_NONE = 0,
    BTN_BACK,
    BTN_TIMER,
    BTN_RESET,
    BTN_ADD,
    BTN_SETTINGS,
    BTN_POWER,
    BTN_LANG_EN,
    BTN_LANG_ZH,
    BTN_PREV,
    BTN_NEXT,
    BTN_EDIT,
    BTN_START,
    BTN_OPTION,
    BTN_SAVE,
    BTN_KEY,
    BTN_TIME_MINUS,
    BTN_TIME_PLUS,
};

static const i18n_id_t s_row_id[ROW_COUNT] = {
    I18N_DEVELOP, I18N_STOP, I18N_FIX, I18N_WASH_AID, I18N_WASH,
};

static uint8_t s_fb[APP_FB_SIZE];

static ddb_recipe_t s_recipes[DDB_MAX_RECIPES];
static uint8_t s_file_buf[DDB_FILE_MAX + 64];
static int s_recipe_count;
static int s_load_state = LOAD_OK;

static ddt_cfg_t s_cfg;
static bool s_power_off_requested;

static ddb_recipe_t s_editor_recipe;
static int s_editor_index = -1;
static int s_editor_tab;
static bool s_editor_upper = true;
static int s_editor_status = -1;
static ddb_recipe_t s_save_recipes[DDB_MAX_RECIPES];
static uint8_t s_ddb_out[DDB_FILE_MAX];

static int s_screen = SCREEN_LAUNCHER;
static int s_selected;
static int s_page;

static uint32_t s_duration_ms[ROW_COUNT];

static int      s_timer_state = TIMER_IDLE;
static int      s_current;
static uint32_t s_elapsed_ms;
static uint32_t s_last_ms;
static int      s_last_sec = -1;

static bool     s_anim_active;
static uint32_t s_anim_start_ms;
static int      s_icon_frame;

static bool     s_ghost_pending;
static uint32_t s_ghost_at_ms;
static bool     s_ghost_after_anim;

static int      s_pressed_button = BTN_NONE;
static int      s_pressed_row = -1;
static bool     s_touch_down;
static int      s_last_touch_x;
static int      s_last_touch_y;

/* ── helpers ──────────────────────────────────────────────────────────── */

static bool hit(int x, int y, int x0, int y0, int x1, int y1)
{
    return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

static void draw_button_frame(int x, int y, int w, int h, bool pressed)
{
    gfx_fill_rect(s_fb, x, y, x + w - 1, y + h - 1, GFX_BLACK);
    if (!pressed) {
        gfx_fill_rect(s_fb, x + 1, y + 1, x + w - 2, y + h - 2, GFX_WHITE);
    }
}

static void draw_id_button(int x, int y, int w, int h, i18n_id_t id,
                           bool pressed, bool enabled)
{
    draw_button_frame(x, y, w, h, pressed);

    const int tw = i18n_width(id);
    const int tx = x + (w - tw) / 2;
    const int ty = y + (h - FUSION_TEXT_HEIGHT) / 2;

    if (pressed) {
        i18n_draw(s_fb, tx, ty, id, GFX_WHITE);
    } else {
        i18n_draw(s_fb, tx, ty, id, enabled ? GFX_BLACK : GFX_GREY_DARK);
    }
}

static void draw_logo(const unsigned char *data, int w, int h, int stride,
                      int x, int y, int color)
{
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            if (data[row * stride + (col >> 3)] & (0x80u >> (col & 7))) {
                gfx_put_pixel(s_fb, x + col, y + row, color);
            }
        }
    }
}

/* ── launcher ─────────────────────────────────────────────────────────── */

static int page_count(void)
{
    const int pages = (s_recipe_count + R_ROWS - 1) / R_ROWS;

    return pages < 1 ? 1 : pages;
}

static void load_config(void)
{
    char buf[256];
    size_t len = 0;

    ddt_cfg_defaults(&s_cfg);

    if (hal_storage_read("ddt.cfg", buf, sizeof(buf), &len) == HAL_STORAGE_OK) {
        ddt_cfg_parse(buf, len, &s_cfg);
    }

    i18n_set(s_cfg.ui_language == DDT_LANG_ZH ? I18N_ZH : I18N_EN);
}

static void save_config(void)
{
    char buf[128];

    s_cfg.ui_language =
        (i18n_get() == I18N_ZH) ? DDT_LANG_ZH : DDT_LANG_EN;

    const int n = ddt_cfg_format(&s_cfg, buf, sizeof(buf));
    if (n > 0) {
        (void)hal_storage_write("ddt.cfg", buf, (size_t)n);
    }
}

static void load_recipes(void)
{
    size_t len = 0;
    const hal_storage_result_t r =
        hal_storage_read("dev.ddb", s_file_buf, sizeof(s_file_buf), &len);

    s_recipe_count = 0;

    if (r == HAL_STORAGE_OK) {
        const ddb_result_t parsed = ddb_parse(s_file_buf, len, s_recipes,
                                              DDB_MAX_RECIPES,
                                              &s_recipe_count);
        if (parsed != DDB_OK) {
            s_recipe_count = 0;
            s_load_state = LOAD_NO_FILE;
        } else {
            s_load_state = LOAD_OK;
        }
        return;
    }

    s_load_state = (r == HAL_STORAGE_NO_MEDIA) ? LOAD_NO_MEDIA : LOAD_NO_FILE;
}

static i18n_id_t empty_message(void)
{
    return (s_load_state == LOAD_NO_MEDIA) ? I18N_NO_CARD : I18N_NO_RECIPES;
}

static void draw_lang_cell(int x, const char *text, bool active, bool pressed)
{
    const bool inverted = active || pressed;

    gfx_fill_rect(s_fb, x, L_LANG_Y, x + L_LANG_W - 1,
                  L_LANG_Y + L_LANG_H - 1, GFX_BLACK);
    if (!inverted) {
        gfx_fill_rect(s_fb, x + 1, L_LANG_Y + 1, x + L_LANG_W - 2,
                      L_LANG_Y + L_LANG_H - 2, GFX_WHITE);
    }

    const int tw = fusion_text_width(text);
    fusion_draw_text(s_fb, x + (L_LANG_W - tw) / 2,
                     L_LANG_Y + (L_LANG_H - FUSION_TEXT_HEIGHT) / 2, text,
                     inverted ? GFX_WHITE : GFX_BLACK);
}

static void draw_lang_switch(void)
{
    draw_lang_cell(L_LANG_EN_X, "EN", i18n_get() == I18N_EN,
                   s_pressed_button == BTN_LANG_EN);
    draw_lang_cell(L_LANG_ZH_X, "ZH-CN", i18n_get() == I18N_ZH,
                   s_pressed_button == BTN_LANG_ZH);
}

static void draw_launcher_header(void)
{
    gfx_fill_rect(s_fb, L_BTN_X, L_TITLE_BAR_Y, RIGHT_X,
                  L_TITLE_BAR_Y + L_TITLE_BAR_H - 1, GFX_BLACK);

    /* White divider between the logo and the recipe column. */
    gfx_fill_rect(s_fb, HEADER_DIV_X, L_TITLE_BAR_Y, HEADER_DIV_X,
                  L_TITLE_BAR_Y + L_TITLE_BAR_H - 1, GFX_WHITE);

    draw_logo(LOGO_SM, LOGO_SM_W, LOGO_SM_H, LOGO_SM_STRIDE, L_BTN_X,
              L_LOGO_Y, GFX_WHITE);

    i18n_draw(s_fb, R_TEXT_X, L_TITLE_Y, I18N_RECIPES, GFX_WHITE);

    char count_text[16];
    snprintf(count_text, sizeof(count_text), "%d/%d", s_recipe_count,
             DDB_MAX_RECIPES);
    const int count_w = fusion_text_width(count_text);
    fusion_draw_text(s_fb, RIGHT_X - 4 - count_w, L_TITLE_Y, count_text,
                     GFX_WHITE);
}

static void draw_recipe_row(int row)
{
    const int index = s_page * R_ROWS + row;
    const int y = R_LIST_Y + row * R_ROW_H;

    if (index >= s_recipe_count) {
        return;
    }

    const ddb_recipe_t *recipe = &s_recipes[index];

    gfx_set_clip(R_TEXT_X, y, R_TEXT_X1, y + FUSION_TEXT_HEIGHT - 1);
    fusion_draw_text(s_fb, R_TEXT_X, y, recipe->film, GFX_BLACK);
    gfx_clear_clip();

    gfx_set_clip(R_TEXT_X, y + 13, R_TEXT_X1,
                 y + 13 + FUSION_TEXT_HEIGHT - 1);
    fusion_draw_text(s_fb, R_TEXT_X, y + 13, recipe->developer,
                     GFX_GREY_DARK);
    gfx_clear_clip();

    const int btn_y = y + R_ROW_BTN_Y_OFF;

    draw_id_button(R_EDIT_X, btn_y, R_EDIT_W, R_ROW_BTN_H, I18N_EDIT,
                   s_pressed_button == BTN_EDIT && s_pressed_row == index,
                   true);
    draw_id_button(R_START_X, btn_y, R_START_W, R_ROW_BTN_H, I18N_START,
                   s_pressed_button == BTN_START && s_pressed_row == index,
                   true);

    gfx_fill_rect(s_fb, R_LIST_X, y + R_ROW_H - 3, RIGHT_X - 1,
                  y + R_ROW_H - 3, GFX_GREY_LIGHT);
}

static void draw_launcher(void)
{
    memset(s_fb, COL_WHITE, sizeof(s_fb));

    draw_launcher_header();

    draw_id_button(L_BTN_X, L_ADD_Y, L_BTN_W, L_BTN_H, I18N_ADD_RECIPE,
                   s_pressed_button == BTN_ADD,
                   s_recipe_count < DDB_MAX_RECIPES);
    draw_id_button(L_BTN_X, L_SETTINGS_Y, L_BTN_W, L_BTN_H, I18N_SETTINGS,
                   s_pressed_button == BTN_SETTINGS, true);
    draw_id_button(L_BTN_X, L_POWER_Y, L_BTN_W, L_BTN_H, I18N_POWER_OFF,
                   s_pressed_button == BTN_POWER, true);
    draw_lang_switch();

    for (int row = 0; row < R_ROWS; row++) {
        draw_recipe_row(row);
    }

    if (s_recipe_count == 0) {
        const i18n_id_t message = empty_message();
        const int tw = i18n_width(message);
        i18n_draw(s_fb, R_LIST_X + (RIGHT_X - R_LIST_X - tw) / 2, 76, message,
                  GFX_GREY_DARK);
    }

    /* Pager. */
    const int pages = page_count();

    draw_id_button(R_PREV_X, R_PAGER_Y, R_PREV_W, R_PAGER_H, I18N_PREV_PAGE,
                   s_pressed_button == BTN_PREV, s_page > 0);
    draw_id_button(R_NEXT_X, R_PAGER_Y, R_NEXT_W, R_PAGER_H, I18N_NEXT_PAGE,
                   s_pressed_button == BTN_NEXT, s_page + 1 < pages);

    char page_text[16];
    snprintf(page_text, sizeof(page_text), "%d/%d", s_page + 1, pages);
    const int page_w = fusion_text_width(page_text);
    fusion_draw_text(s_fb, (R_PREV_X + R_PREV_W + R_NEXT_X - page_w) / 2,
                     R_PAGER_Y + 3, page_text, GFX_BLACK);
}

/* ── settings ─────────────────────────────────────────────────────────── */

static i18n_id_t option_label(int index)
{
    switch (index) {
    case 0:  return I18N_TANK_ANIMATION;
    case 1:  return I18N_SHAKE_ALERT;
    default: return I18N_STAGE_ALERT;
    }
}

static bool option_value(int index)
{
    switch (index) {
    case 0:  return s_cfg.tank_animation;
    case 1:  return s_cfg.shake_alert_sound;
    default: return s_cfg.stage_alert_sound;
    }
}

static void option_toggle(int index)
{
    bool *value;

    switch (index) {
    case 0:  value = &s_cfg.tank_animation;  break;
    case 1:  value = &s_cfg.shake_alert_sound; break;
    default: value = &s_cfg.stage_alert_sound; break;
    }

    *value = !*value;
}

static void draw_top_back(bool pressed)
{
    if (pressed) {
        gfx_fill_rect(s_fb, BACK_X + 1, BACK_Y + 1, BACK_X + BACK_W - 2,
                      BACK_Y + BACK_H - 2, GFX_WHITE);
    }

    const int tw = i18n_width(I18N_BACK);
    const int tx = BACK_X + (BACK_W - tw) / 2;
    const int ty = TOP_Y + (TOP_H - FUSION_TEXT_HEIGHT) / 2;
    i18n_draw(s_fb, tx, ty, I18N_BACK, pressed ? GFX_BLACK : GFX_WHITE);
}

static void draw_toggle(int x, int y, bool on, bool pressed)
{
    const bool filled = pressed ? !on : on;

    gfx_fill_rect(s_fb, x, y, x + SET_TOGGLE_W - 1, y + SET_TOGGLE_H - 1,
                  GFX_BLACK);
    if (!filled) {
        gfx_fill_rect(s_fb, x + 1, y + 1, x + SET_TOGGLE_W - 2,
                      y + SET_TOGGLE_H - 2, GFX_WHITE);
    }

    const i18n_id_t id = on ? I18N_ON : I18N_OFF;
    const int tw = i18n_width(id);
    const int tx = x + (SET_TOGGLE_W - tw) / 2;
    const int ty = y + (SET_TOGGLE_H - FUSION_TEXT_HEIGHT) / 2;
    i18n_draw(s_fb, tx, ty, id, filled ? GFX_WHITE : GFX_BLACK);
}

static void draw_settings(void)
{
    memset(s_fb, COL_WHITE, sizeof(s_fb));

    gfx_fill_rect(s_fb, TOP_X, TOP_Y, RIGHT_X, TOP_Y + TOP_H - 1,
                  GFX_BLACK);
    draw_top_back(s_pressed_button == BTN_BACK);
    i18n_draw(s_fb, TITLE_X, TOP_Y + (TOP_H - FUSION_TEXT_HEIGHT) / 2,
              I18N_SETTINGS, GFX_WHITE);

    for (int i = 0; i < SET_OPTION_COUNT; i++) {
        const int y = SET_ROW_Y0 + i * SET_ROW_STEP;
        const bool pressed =
            s_pressed_button == BTN_OPTION && s_pressed_row == i;

        i18n_draw(s_fb, SET_LABEL_X, y + SET_LABEL_Y_OFF, option_label(i),
                  GFX_BLACK);
        draw_toggle(SET_TOGGLE_X, y + SET_TOGGLE_Y_OFF, option_value(i),
                    pressed);

        gfx_fill_rect(s_fb, 16, y + SET_ROW_H - 1, RIGHT_X - 6,
                      y + SET_ROW_H - 1, GFX_GREY_LIGHT);
    }
}

static void open_settings(void)
{
    s_screen = SCREEN_SETTINGS;
    s_pressed_button = BTN_NONE;
    s_pressed_row = -1;
    hal_full_refresh();
}

static void close_settings(void)
{
    s_screen = SCREEN_LAUNCHER;
    s_pressed_button = BTN_NONE;
    s_pressed_row = -1;
    hal_full_refresh();
}

/* ── recipe editor ────────────────────────────────────────────────────── */

static i18n_id_t editor_tab_label(int index)
{
    switch (index) {
    case 0:  return I18N_FILM;
    case 1:  return I18N_DEVELOPER;
    case 2:  return I18N_DEVELOP;
    case 3:  return I18N_STOP;
    case 4:  return I18N_FIX;
    case 5:  return I18N_WASH_AID;
    default: return I18N_WASH;
    }
}

static char *editor_name(void)
{
    return (s_editor_tab == 0) ? s_editor_recipe.film
                               : s_editor_recipe.developer;
}

static void editor_append(char c)
{
    char *name = editor_name();
    const size_t len = strlen(name);

    if (len >= DDB_NAME_MAX) {
        return;
    }
    name[len] = c;
    name[len + 1] = '\0';
}

static void editor_backspace(void)
{
    char *name = editor_name();
    const size_t len = strlen(name);

    if (len > 0) {
        name[len - 1] = '\0';
    }
}

static const char *const s_kb_rows[ED_KB_ROWS] = {
    "0123456789_+",
    "QWERTYUIOP./",
    "ASDFGHJKL-(:",
    "ZXCVBNM,)'&%",
};

static void editor_apply_key(int index)
{
    if (index < 0) {
        return;
    }

    if (index == 48) {
        editor_append(' ');
    } else if (index == 49) {
        s_editor_upper = !s_editor_upper;
    } else if (index == 50) {
        editor_backspace();
    } else if (index < ED_KB_COLS * ED_KB_ROWS) {
        char c = s_kb_rows[index / ED_KB_COLS][index % ED_KB_COLS];
        if (!s_editor_upper && c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        editor_append(c);
    }

    s_editor_status = -1;
}

static void draw_editor_key(int x, int y, int w, int h, const char *label,
                            bool pressed)
{
    gfx_fill_rect(s_fb, x, y, x + w - 1, y + h - 1, GFX_BLACK);
    if (!pressed) {
        gfx_fill_rect(s_fb, x + 1, y + 1, x + w - 2, y + h - 2, GFX_WHITE);
    }

    const int tw = fusion_text_width(label);
    const int tx = x + (w - tw) / 2;
    const int ty = y + (h - FUSION_TEXT_HEIGHT) / 2;
    fusion_draw_text(s_fb, tx, ty, label, pressed ? GFX_WHITE : GFX_BLACK);
}

static void draw_top_save(bool pressed)
{
    if (pressed) {
        gfx_fill_rect(s_fb, ED_SAVE_X + 1, TOP_Y + 1, ED_SAVE_X + ED_SAVE_W - 2,
                      TOP_Y + TOP_H - 2, GFX_WHITE);
    }

    const int tw = i18n_width(I18N_SAVE);
    const int tx = ED_SAVE_X + (ED_SAVE_W - tw) / 2;
    const int ty = TOP_Y + (TOP_H - FUSION_TEXT_HEIGHT) / 2;
    i18n_draw(s_fb, tx, ty, I18N_SAVE, pressed ? GFX_BLACK : GFX_WHITE);
}

static void draw_editor_header(void)
{
    gfx_fill_rect(s_fb, TOP_X, TOP_Y, RIGHT_X, TOP_Y + TOP_H - 1,
                  GFX_BLACK);

    draw_top_back(s_pressed_button == BTN_BACK);
    draw_top_save(s_pressed_button == BTN_SAVE);

    const i18n_id_t title =
        (s_editor_index < 0) ? I18N_NEW_RECIPE : I18N_EDIT_RECIPE;
    const int tw = i18n_width(title);
    const int x0 = BACK_X + BACK_W + 8;
    const int x1 = ED_SAVE_X - 8;
    const int tx = x0 + ((x1 - x0) - tw) / 2;
    const int ty = TOP_Y + (TOP_H - FUSION_TEXT_HEIGHT) / 2;

    gfx_set_clip(x0, TOP_Y, x1, TOP_Y + TOP_H - 1);
    i18n_draw(s_fb, tx, ty, title, GFX_WHITE);
    gfx_clear_clip();
}

static void draw_editor_tabs(void)
{
    for (int i = 0; i < ED_TAB_COUNT; i++) {
        const int y = ED_TAB_Y + i * ED_TAB_H;
        const bool selected = (i == s_editor_tab);

        gfx_fill_rect(s_fb, ED_TAB_X, y + ED_TAB_H - 1,
                      ED_TAB_X + ED_TAB_W - 1, y + ED_TAB_H - 1,
                      GFX_GREY_LIGHT);
        if (selected) {
            gfx_fill_rect(s_fb, ED_TAB_X, y, ED_TAB_X + ED_TAB_W - 1,
                          y + ED_TAB_H - 2, GFX_BLACK);
        }

        i18n_draw(s_fb, ED_TAB_X + 6, y + 4, editor_tab_label(i),
                  selected ? GFX_WHITE : GFX_BLACK);
    }

    gfx_fill_rect(s_fb, ED_TAB_X + ED_TAB_W, ED_TAB_Y,
                  ED_TAB_X + ED_TAB_W, ED_TAB_Y + ED_TAB_COUNT * ED_TAB_H - 1,
                  GFX_GREY_LIGHT);
}

static void draw_name_editor(void)
{
    const char *name = editor_name();

    gfx_fill_rect(s_fb, ED_X, ED_INPUT_Y, ED_RIGHT - 1,
                  ED_INPUT_Y + ED_INPUT_H - 1, GFX_BLACK);
    gfx_fill_rect(s_fb, ED_X + 1, ED_INPUT_Y + 1, ED_RIGHT - 2,
                  ED_INPUT_Y + ED_INPUT_H - 2, GFX_WHITE);

    gfx_set_clip(ED_X + 4, ED_INPUT_Y + 1, ED_RIGHT - 5,
                 ED_INPUT_Y + ED_INPUT_H - 2);
    fusion_draw_text(s_fb, ED_X + 4, ED_INPUT_Y + 3, name, GFX_BLACK);
    gfx_clear_clip();

    const int name_w = fusion_text_width(name);
    if (name_w < ED_RIGHT - ED_X - 10) {
        const int cx = ED_X + 4 + name_w;
        gfx_fill_rect(s_fb, cx, ED_INPUT_Y + 3, cx,
                      ED_INPUT_Y + 3 + FUSION_TEXT_HEIGHT - 1, GFX_BLACK);
    }

    for (int r = 0; r < ED_KB_ROWS; r++) {
        const int y = ED_KB_Y + r * (ED_KB_KEY_H + ED_KB_GAP);

        for (int c = 0; c < ED_KB_COLS; c++) {
            const int index = r * ED_KB_COLS + c;
            char key = s_kb_rows[r][c];

            if (!s_editor_upper && key >= 'A' && key <= 'Z') {
                key = (char)(key - 'A' + 'a');
            }

            char label[2] = { key, '\0' };
            const int x = ED_KB_X + c * (ED_KB_KEY_W + ED_KB_GAP);
            draw_editor_key(x, y, ED_KB_KEY_W, ED_KB_KEY_H, label,
                            s_pressed_button == BTN_KEY &&
                            s_pressed_row == index);
        }
    }

    draw_editor_key(ED_KB_SPACE_X, ED_KB_ACTION_Y, ED_KB_SPACE_W,
                    ED_KB_ACTION_H, "Space",
                    s_pressed_button == BTN_KEY && s_pressed_row == 48);
    draw_editor_key(ED_KB_SHIFT_X, ED_KB_ACTION_Y, ED_KB_SHIFT_W,
                    ED_KB_ACTION_H, "Shift",
                    s_pressed_button == BTN_KEY && s_pressed_row == 49);
    draw_editor_key(ED_KB_DEL_X, ED_KB_ACTION_Y, ED_KB_DEL_W,
                    ED_KB_ACTION_H, "Del",
                    s_pressed_button == BTN_KEY && s_pressed_row == 50);
}

static void draw_time_box(int x, int y, int w, int h, const char *text)
{
    gfx_fill_rect(s_fb, x, y, x + w - 1, y + h - 1, GFX_BLACK);
    gfx_fill_rect(s_fb, x + 1, y + 1, x + w - 2, y + h - 2, GFX_WHITE);

    const int tw = fusion_text_width(text);
    fusion_draw_text(s_fb, x + (w - tw) / 2, y + (h - FUSION_TEXT_HEIGHT) / 2,
                     text, GFX_BLACK);
}

static void draw_time_editor(void)
{
    const int slot = s_editor_tab - 2;
    const uint16_t seconds = s_editor_recipe.seconds[slot];
    const unsigned mm = seconds / 60u;
    const unsigned ss = seconds % 60u;
    char mtext[8];
    char stext[8];

    snprintf(mtext, sizeof(mtext), "%02u", mm);
    snprintf(stext, sizeof(stext), "%02u", ss);

    const int minutes_w = i18n_width(I18N_MINUTES);
    const int seconds_w = i18n_width(I18N_SECONDS);
    i18n_draw(s_fb, TIME_COL0_X + (TIME_COL_W - minutes_w) / 2, 38,
              I18N_MINUTES, GFX_BLACK);
    i18n_draw(s_fb, TIME_COL1_X + (TIME_COL_W - seconds_w) / 2, 38,
              I18N_SECONDS, GFX_BLACK);

    const bool minus0 = s_pressed_button == BTN_TIME_MINUS && s_pressed_row == 0;
    const bool plus0 = s_pressed_button == BTN_TIME_PLUS && s_pressed_row == 0;
    const bool minus1 = s_pressed_button == BTN_TIME_MINUS && s_pressed_row == 1;
    const bool plus1 = s_pressed_button == BTN_TIME_PLUS && s_pressed_row == 1;

    draw_editor_key(TIME_COL0_X, TIME_MINUS_Y, TIME_COL_W, TIME_BTN_H, "-", minus0);
    draw_editor_key(TIME_COL1_X, TIME_MINUS_Y, TIME_COL_W, TIME_BTN_H, "-", minus1);
    draw_time_box(TIME_COL0_X, TIME_VALUE_Y, TIME_COL_W, TIME_VALUE_H, mtext);
    draw_time_box(TIME_COL1_X, TIME_VALUE_Y, TIME_COL_W, TIME_VALUE_H, stext);
    draw_editor_key(TIME_COL0_X, TIME_PLUS_Y, TIME_COL_W, TIME_BTN_H, "+", plus0);
    draw_editor_key(TIME_COL1_X, TIME_PLUS_Y, TIME_COL_W, TIME_BTN_H, "+", plus1);

    fusion_draw_text(s_fb, 202, TIME_VALUE_Y + 9, ":", GFX_BLACK);
}

static void draw_editor_status(void)
{
    if (s_editor_status < 0) {
        return;
    }

    const i18n_id_t id = (i18n_id_t)s_editor_status;
    const int tw = i18n_width(id);
    i18n_draw(s_fb, (HAL_W - tw) / 2, ED_STATUS_Y, id, GFX_BLACK);
}

static void draw_editor(void)
{
    memset(s_fb, COL_WHITE, sizeof(s_fb));

    draw_editor_header();
    draw_editor_tabs();

    if (s_editor_tab < 2) {
        draw_name_editor();
    } else {
        draw_time_editor();
    }

    draw_editor_status();
}

static void open_editor(int index)
{
    static const uint16_t defaults[ROW_COUNT] = {
        10u * 60u, 1u * 60u, 5u * 60u, 2u * 60u, 10u * 60u + 30u,
    };

    if (index < 0) {
        if (s_recipe_count >= DDB_MAX_RECIPES) {
            return;
        }
    } else if (index >= s_recipe_count) {
        return;
    }

    s_editor_index = index;

    if (index >= 0) {
        s_editor_recipe = s_recipes[index];
    } else {
        memset(&s_editor_recipe, 0, sizeof(s_editor_recipe));
        for (int i = 0; i < ROW_COUNT; i++) {
            s_editor_recipe.seconds[i] = defaults[i];
        }
    }

    s_editor_tab = 0;
    s_editor_upper = true;
    s_editor_status = -1;
    s_screen = SCREEN_EDITOR;
    s_pressed_button = BTN_NONE;
    s_pressed_row = -1;
    hal_full_refresh();
}

static void close_editor(void)
{
    s_screen = SCREEN_LAUNCHER;
    s_editor_status = -1;
    s_pressed_button = BTN_NONE;
    s_pressed_row = -1;
    hal_full_refresh();
}

static bool editor_save(void)
{
    int count = s_recipe_count;
    int index = s_editor_index;

    if (index < 0) {
        if (count >= DDB_MAX_RECIPES) {
            s_editor_status = I18N_SAVE_FAILED;
            return false;
        }
        index = count;
        count++;
    } else if (index >= count) {
        s_editor_status = I18N_SAVE_FAILED;
        return false;
    }

    if (s_recipe_count > 0) {
        memcpy(s_save_recipes, s_recipes,
               (size_t)s_recipe_count * sizeof(ddb_recipe_t));
    }
    s_save_recipes[index] = s_editor_recipe;

    size_t len = 0;
    if (ddb_encode(s_save_recipes, count, s_ddb_out, sizeof(s_ddb_out),
                   &len) != DDB_OK ||
        hal_storage_write("dev.ddb", s_ddb_out, len) != HAL_STORAGE_OK) {
        s_editor_status = I18N_SAVE_FAILED;
        return false;
    }

    load_recipes();

    s_page = index / R_ROWS;
    if (s_page >= page_count()) {
        s_page = page_count() - 1;
    }

    s_editor_status = -1;
    s_screen = SCREEN_LAUNCHER;
    s_pressed_button = BTN_NONE;
    s_pressed_row = -1;
    hal_full_refresh();
    return true;
}

static void editor_adjust_time(int column, bool plus)
{
    const int slot = s_editor_tab - 2;
    int seconds = (int)s_editor_recipe.seconds[slot];
    const int step = (column == 0) ? 60 : 10;

    seconds += plus ? step : -step;
    if (seconds < 0) {
        seconds = 0;
    }
    if (seconds > 99 * 60 + 59) {
        seconds = 99 * 60 + 59;
    }

    s_editor_recipe.seconds[slot] = (uint16_t)seconds;
    s_editor_status = -1;
}

static bool editor_time_hit(int x, int y, int *column, bool *plus)
{
    for (int c = 0; c < 2; c++) {
        const int bx = (c == 0) ? TIME_COL0_X : TIME_COL1_X;

        if (hit(x, y, bx, TIME_MINUS_Y, bx + TIME_COL_W - 1,
                TIME_MINUS_Y + TIME_BTN_H - 1)) {
            *column = c;
            *plus = false;
            return true;
        }
        if (hit(x, y, bx, TIME_PLUS_Y, bx + TIME_COL_W - 1,
                TIME_PLUS_Y + TIME_BTN_H - 1)) {
            *column = c;
            *plus = true;
            return true;
        }
    }
    return false;
}

static void editor_touch(int x, int y)
{
    if (hit(x, y, BACK_X, BACK_Y, BACK_X + BACK_W - 1,
            BACK_Y + BACK_H - 1)) {
        s_pressed_button = BTN_BACK;
        return;
    }

    if (hit(x, y, ED_SAVE_X, TOP_Y, ED_SAVE_X + ED_SAVE_W - 1,
            TOP_Y + TOP_H - 1)) {
        s_pressed_button = BTN_SAVE;
        return;
    }

    if (x >= ED_TAB_X && x < ED_TAB_X + ED_TAB_W &&
        y >= ED_TAB_Y && y < ED_TAB_Y + ED_TAB_COUNT * ED_TAB_H) {
        s_editor_tab = (y - ED_TAB_Y) / ED_TAB_H;
        s_editor_status = -1;
        return;
    }

    if (s_editor_tab < 2) {
        for (int r = 0; r < ED_KB_ROWS; r++) {
            const int ky = ED_KB_Y + r * (ED_KB_KEY_H + ED_KB_GAP);

            for (int c = 0; c < ED_KB_COLS; c++) {
                const int kx = ED_KB_X + c * (ED_KB_KEY_W + ED_KB_GAP);

                if (hit(x, y, kx, ky, kx + ED_KB_KEY_W - 1,
                        ky + ED_KB_KEY_H - 1)) {
                    const int index = r * ED_KB_COLS + c;
                    s_pressed_button = BTN_KEY;
                    s_pressed_row = index;
                    editor_apply_key(index);
                    return;
                }
            }
        }

        if (hit(x, y, ED_KB_SPACE_X, ED_KB_ACTION_Y,
                ED_KB_SPACE_X + ED_KB_SPACE_W - 1,
                ED_KB_ACTION_Y + ED_KB_ACTION_H - 1)) {
            s_pressed_button = BTN_KEY;
            s_pressed_row = 48;
            editor_apply_key(48);
            return;
        }
        if (hit(x, y, ED_KB_SHIFT_X, ED_KB_ACTION_Y,
                ED_KB_SHIFT_X + ED_KB_SHIFT_W - 1,
                ED_KB_ACTION_Y + ED_KB_ACTION_H - 1)) {
            s_pressed_button = BTN_KEY;
            s_pressed_row = 49;
            editor_apply_key(49);
            return;
        }
        if (hit(x, y, ED_KB_DEL_X, ED_KB_ACTION_Y,
                ED_KB_DEL_X + ED_KB_DEL_W - 1,
                ED_KB_ACTION_Y + ED_KB_ACTION_H - 1)) {
            s_pressed_button = BTN_KEY;
            s_pressed_row = 50;
            editor_apply_key(50);
            return;
        }
    } else {
        int column = 0;
        bool plus = false;

        if (editor_time_hit(x, y, &column, &plus)) {
            s_pressed_button = plus ? BTN_TIME_PLUS : BTN_TIME_MINUS;
            s_pressed_row = column;
            editor_adjust_time(column, plus);
        }
    }
}

static void run_power_off(void)
{
    save_config();
    hal_beep_stop();
    hal_full_refresh();

    memset(s_fb, COL_WHITE, sizeof(s_fb));

    const int fx0 = 10;
    const int fy0 = 10;
    const int fx1 = HAL_W - 11;
    const int fy1 = HAL_H - 11;

    gfx_fill_rect(s_fb, fx0, fy0, fx1, fy0 + 1, GFX_BLACK);
    gfx_fill_rect(s_fb, fx0, fy1 - 1, fx1, fy1, GFX_BLACK);
    gfx_fill_rect(s_fb, fx0, fy0, fx0 + 1, fy1, GFX_BLACK);
    gfx_fill_rect(s_fb, fx1 - 1, fy0, fx1, fy1, GFX_BLACK);

    const char *sub = "Powered Off";
    const int sub_w = fusion_text_width(sub);

    draw_logo(LOGO_LG, LOGO_LG_W, LOGO_LG_H, LOGO_LG_STRIDE,
              (HAL_W - LOGO_LG_W) / 2, 70, GFX_BLACK);
    fusion_draw_text(s_fb, (HAL_W - sub_w) / 2, 100, sub, GFX_BLACK);

    for (int i = 0; i < 170 && !hal_quit(); i++) {
        hal_present(s_fb);
    }
    hal_power_off();
}

/* ── timer ────────────────────────────────────────────────────────────── */

static void ghost_cancel(void)
{
    s_ghost_pending = false;
    s_ghost_after_anim = false;
}

static void anim_start(uint32_t now)
{
    s_anim_active = true;
    s_anim_start_ms = now;
    s_icon_frame = 0;
}

static void anim_stop(void)
{
    s_anim_active = false;
    s_icon_frame = 0;
}

static void anim_update(uint32_t now)
{
    if (!s_anim_active) {
        s_icon_frame = 0;
        return;
    }

    const uint32_t elapsed = now - s_anim_start_ms;
    if (elapsed >= ANIM_MS) {
        const bool ghost = s_ghost_after_anim;
        anim_stop();
        s_ghost_after_anim = false;
        if (ghost) {
            s_ghost_pending = true;
            s_ghost_at_ms = now;
        }
        return;
    }

    s_icon_frame = (int)(elapsed / ANIM_FRAME_MS);
    if (s_icon_frame >= TANK_FRAME_COUNT) {
        s_icon_frame = 0;
    }
}

static void reset_timer(void)
{
    ghost_cancel();
    s_timer_state = TIMER_IDLE;
    s_current = 0;
    s_elapsed_ms = 0;
    s_last_ms = hal_ticks_ms();
    s_last_sec = -1;
    anim_stop();
    hal_beep_stop();
}

static void start_timer(void)
{
    ghost_cancel();
    s_timer_state = TIMER_RUNNING;
    s_elapsed_ms = 0;
    s_last_ms = hal_ticks_ms();
    s_last_sec = -1;
    anim_stop();
    hal_beep_stop();
}

static void pause_timer(void)
{
    ghost_cancel();
    s_timer_state = TIMER_PAUSED;
    anim_stop();
    hal_beep_stop();
}

static void resume_timer(void)
{
    ghost_cancel();
    s_timer_state = TIMER_RUNNING;
    s_last_ms = hal_ticks_ms();
    s_last_sec = (int)(s_elapsed_ms / 1000u);
}

static void next_timer(void)
{
    ghost_cancel();
    hal_beep_stop();
    anim_stop();

    if (s_current + 1 < ROW_COUNT) {
        s_current++;
        s_timer_state = TIMER_RUNNING;
        s_elapsed_ms = 0;
        s_last_ms = hal_ticks_ms();
        s_last_sec = -1;
    } else {
        reset_timer();
    }
}

static i18n_id_t timer_button_id(void)
{
    switch (s_timer_state) {
    case TIMER_RUNNING: return I18N_PAUSE;
    case TIMER_PAUSED:  return I18N_RESUME;
    case TIMER_DONE:    return I18N_NEXT;
    default:            return I18N_START;
    }
}

static void timer_button_press(void)
{
    switch (s_timer_state) {
    case TIMER_IDLE:    start_timer();  break;
    case TIMER_RUNNING: pause_timer();  break;
    case TIMER_PAUSED:  resume_timer(); break;
    case TIMER_DONE:    next_timer();   break;
    default:            break;
    }
}

static int row_progress(int i)
{
    if (i < s_current) {
        return 100;
    }
    if (i > s_current) {
        return 0;
    }
    if (s_duration_ms[i] == 0) {
        return 100;
    }
    return (int)((uint64_t)s_elapsed_ms * 100u / s_duration_ms[i]);
}

static uint32_t row_remaining_ms(int i)
{
    if (i < s_current) {
        return 0;
    }
    if (i > s_current) {
        return s_duration_ms[i];
    }
    if (s_elapsed_ms >= s_duration_ms[i]) {
        return 0;
    }
    return s_duration_ms[i] - s_elapsed_ms;
}

static void format_mmss(uint32_t ms, char *buf, int size)
{
    const uint32_t sec = (ms + 999u) / 1000u;

    snprintf(buf, (size_t)size, "%02u:%02u", (unsigned)(sec / 60u),
             (unsigned)(sec % 60u));
}

static void draw_tank_frame(int frame)
{
    if (frame < 0 || frame >= TANK_FRAME_COUNT) {
        frame = 0;
    }

    const unsigned char *data = TANK_FRAMES[frame];
    for (int y = 0; y < TANK_FRAME_H; y++) {
        for (int x = 0; x < TANK_FRAME_W; x++) {
            if (data[y * TANK_FRAME_STRIDE + (x >> 3)] &
                (0x80u >> (x & 7))) {
                gfx_put_pixel(s_fb, ICON_X + x, ICON_Y + y, GFX_BLACK);
            }
        }
    }
}

static void draw_timer_header(void)
{
    const ddb_recipe_t *recipe = &s_recipes[s_selected];
    char title[64];

    if (recipe->film[0] != '\0' && recipe->developer[0] != '\0') {
        snprintf(title, sizeof(title), "%s / %s", recipe->film,
                 recipe->developer);
    } else if (recipe->film[0] != '\0') {
        snprintf(title, sizeof(title), "%s", recipe->film);
    } else {
        snprintf(title, sizeof(title), "%s", recipe->developer);
    }

    gfx_fill_rect(s_fb, TOP_X, TOP_Y, RIGHT_X, TOP_Y + TOP_H - 1,
                  GFX_BLACK);

    if (s_timer_state != TIMER_RUNNING) {
        draw_top_back(s_pressed_button == BTN_BACK);
    }

    const int text_y = TOP_Y + (TOP_H - FUSION_TEXT_HEIGHT) / 2;
    gfx_set_clip(TITLE_X, TOP_Y, RIGHT_X - 4, TOP_Y + TOP_H - 1);
    fusion_draw_text(s_fb, TITLE_X, text_y, title, GFX_WHITE);
    gfx_clear_clip();
}

static void draw_row(int i)
{
    const int y = ROW_Y0 + i * ROW_STEP;
    const int bar_y = y + BAR_Y_OFF;
    const i18n_id_t id = s_row_id[i];
    const int label_w = i18n_width(id);

    if (i == s_current) {
        gfx_fill_rect(s_fb, LABEL_X - 2, y - 2, LABEL_X + label_w + 1,
                      y + FUSION_TEXT_HEIGHT + 1, GFX_BLACK);
        i18n_draw(s_fb, LABEL_X, y, id, GFX_WHITE);
    } else {
        i18n_draw(s_fb, LABEL_X, y, id, GFX_BLACK);
    }

    int progress = row_progress(i);
    if (progress < 0) progress = 0;
    if (progress > 100) progress = 100;

    gfx_fill_rect(s_fb, BAR_X, bar_y, BAR_X + BAR_W - 1, bar_y + BAR_H - 1,
                  GFX_BLACK);
    gfx_fill_rect(s_fb, BAR_X + 1, bar_y + 1, BAR_X + BAR_W - 2,
                  bar_y + BAR_H - 2, GFX_WHITE);

    const int fill = (BAR_W - 2) * progress / 100;
    if (fill > 0) {
        gfx_fill_rect(s_fb, BAR_X + 1, bar_y + 1, BAR_X + fill,
                      bar_y + BAR_H - 2, GFX_BLACK);
    }

    char timebuf[8];
    format_mmss(row_remaining_ms(i), timebuf, sizeof(timebuf));
    const int tw = fusion_text_width(timebuf);
    fusion_draw_text(s_fb, 312 - tw, y, timebuf, GFX_BLACK);
}

static void draw_timer(void)
{
    memset(s_fb, COL_WHITE, sizeof(s_fb));

    draw_timer_header();
    draw_tank_frame(s_icon_frame);

    for (int i = 0; i < ROW_COUNT; i++) {
        draw_row(i);
    }

    draw_id_button(TIMER_BTN_X, TIMER_BTN_Y, TIMER_BTN_W, BTN_H,
                   timer_button_id(), s_pressed_button == BTN_TIMER, true);
    draw_id_button(RESET_BTN_X, TIMER_BTN_Y, RESET_BTN_W, BTN_H, I18N_RESET,
                   s_pressed_button == BTN_RESET, true);
}

/* ── timer ticking ────────────────────────────────────────────────────── */

static bool shake_due(uint32_t sec)
{
    const uint32_t minute = sec / 60u;
    const uint32_t s = sec % 60u;

    return minute == 0u || (minute >= 2u && s < 10u);
}

static bool reminder_due(uint32_t sec)
{
    const uint32_t minute = sec / 60u;
    const uint32_t s = sec % 60u;

    return minute >= 1u && s >= 57u;
}

static void timer_tick(uint32_t now)
{
    if (s_timer_state != TIMER_RUNNING) {
        return;
    }

    const uint32_t duration = s_duration_ms[s_current];
    uint32_t delta = now - s_last_ms;
    s_last_ms = now;

    if (s_elapsed_ms >= duration || delta >= duration - s_elapsed_ms) {
        s_elapsed_ms = duration;
        ghost_cancel();
        s_timer_state = TIMER_DONE;
        s_last_sec = -1;
        anim_stop();
        if (s_cfg.stage_alert_sound) {
            hal_beep_tone(SND_END_HZ, SND_END_MS);
        }
        s_ghost_pending = true;
        s_ghost_at_ms = now + SND_END_MS;
        return;
    }

    s_elapsed_ms += delta;

    const uint32_t sec = s_elapsed_ms / 1000u;
    if ((int)sec != s_last_sec) {
        s_last_sec = (int)sec;
        if (shake_due(sec)) {
            if (s_cfg.shake_alert_sound) {
                hal_beep_tone(SND_SHAKE_HZ, SND_SHAKE_MS);
            }
            if (s_cfg.tank_animation) {
                s_ghost_after_anim =
                    !shake_due(sec + 1u) &&
                    s_elapsed_ms + ANIM_MS + SND_END_MS < duration;
                anim_start(now);
            } else {
                s_ghost_after_anim = false;
            }
        } else if (reminder_due(sec)) {
            if (s_cfg.shake_alert_sound) {
                hal_beep_tone(SND_REMIND_HZ, SND_REMIND_MS);
            }
        }
    }
}

/* ── screen transitions ───────────────────────────────────────────────── */

static void open_recipe(int index)
{
    if (index < 0 || index >= s_recipe_count) {
        return;
    }

    s_selected = index;
    for (int i = 0; i < ROW_COUNT; i++) {
        s_duration_ms[i] = (uint32_t)s_recipes[index].seconds[i] * 1000u;
    }

    s_screen = SCREEN_TIMER;
    reset_timer();
    hal_full_refresh();
}

static void close_recipe(void)
{
    s_screen = SCREEN_LAUNCHER;
    ghost_cancel();
    anim_stop();
    hal_beep_stop();
    hal_full_refresh();
}

/* ── touch ────────────────────────────────────────────────────────────── */

static void launcher_touch(int x, int y)
{
    if (hit(x, y, L_BTN_X, L_ADD_Y, L_BTN_X + L_BTN_W - 1,
            L_ADD_Y + L_BTN_H - 1)) {
        if (s_recipe_count < DDB_MAX_RECIPES) {
            s_pressed_button = BTN_ADD;
        }
        return;
    }

    if (hit(x, y, L_BTN_X, L_SETTINGS_Y, L_BTN_X + L_BTN_W - 1,
            L_SETTINGS_Y + L_BTN_H - 1)) {
        s_pressed_button = BTN_SETTINGS;
        open_settings();
        return;
    }

    if (hit(x, y, L_BTN_X, L_POWER_Y, L_BTN_X + L_BTN_W - 1,
            L_POWER_Y + L_BTN_H - 1)) {
        s_pressed_button = BTN_POWER;
        s_power_off_requested = true;
        return;
    }

    if (hit(x, y, L_LANG_EN_X, L_LANG_Y, L_LANG_EN_X + L_LANG_W - 1,
            L_LANG_Y + L_LANG_H - 1)) {
        s_pressed_button = BTN_LANG_EN;
        i18n_set(I18N_EN);
        return;
    }

    if (hit(x, y, L_LANG_ZH_X, L_LANG_Y, L_LANG_ZH_X + L_LANG_W - 1,
            L_LANG_Y + L_LANG_H - 1)) {
        s_pressed_button = BTN_LANG_ZH;
        i18n_set(I18N_ZH);
        return;
    }

    if (hit(x, y, R_PREV_X, R_PAGER_Y, R_PREV_X + R_PREV_W - 1,
            R_PAGER_Y + R_PAGER_H - 1)) {
        s_pressed_button = BTN_PREV;
        if (s_page > 0) {
            s_page--;
        }
        return;
    }

    if (hit(x, y, R_NEXT_X, R_PAGER_Y, R_NEXT_X + R_NEXT_W - 1,
            R_PAGER_Y + R_PAGER_H - 1)) {
        s_pressed_button = BTN_NEXT;
        if (s_page + 1 < page_count()) {
            s_page++;
        }
        return;
    }

    for (int row = 0; row < R_ROWS; row++) {
        const int index = s_page * R_ROWS + row;
        const int btn_y = R_LIST_Y + row * R_ROW_H + R_ROW_BTN_Y_OFF;

        if (index >= s_recipe_count) {
            continue;
        }

        if (hit(x, y, R_EDIT_X, btn_y, R_EDIT_X + R_EDIT_W - 1,
                btn_y + R_ROW_BTN_H - 1)) {
            s_pressed_button = BTN_EDIT;
            s_pressed_row = index;
            return;
        }

        if (hit(x, y, R_START_X, btn_y, R_START_X + R_START_W - 1,
                btn_y + R_ROW_BTN_H - 1)) {
            s_pressed_button = BTN_START;
            s_pressed_row = index;
            return;
        }
    }
}

static bool start_button_hit(int x, int y, int index)
{
    if (index < 0 || index >= s_recipe_count) {
        return false;
    }

    const int row = index - s_page * R_ROWS;
    if (row < 0 || row >= R_ROWS) {
        return false;
    }

    const int btn_y = R_LIST_Y + row * R_ROW_H + R_ROW_BTN_Y_OFF;
    return hit(x, y, R_START_X, btn_y, R_START_X + R_START_W - 1,
               btn_y + R_ROW_BTN_H - 1);
}

static bool add_button_hit(int x, int y)
{
    return hit(x, y, L_BTN_X, L_ADD_Y, L_BTN_X + L_BTN_W - 1,
               L_ADD_Y + L_BTN_H - 1);
}

static bool edit_button_hit(int x, int y, int index)
{
    if (index < 0 || index >= s_recipe_count) {
        return false;
    }

    const int row = index - s_page * R_ROWS;
    if (row < 0 || row >= R_ROWS) {
        return false;
    }

    const int btn_y = R_LIST_Y + row * R_ROW_H + R_ROW_BTN_Y_OFF;
    return hit(x, y, R_EDIT_X, btn_y, R_EDIT_X + R_EDIT_W - 1,
               btn_y + R_ROW_BTN_H - 1);
}

static void timer_touch(int x, int y)
{
    if (hit(x, y, TIMER_BTN_X, TIMER_BTN_Y, TIMER_BTN_X + TIMER_BTN_W - 1,
            TIMER_BTN_Y + BTN_H - 1)) {
        s_pressed_button = BTN_TIMER;
        timer_button_press();
        return;
    }

    if (hit(x, y, RESET_BTN_X, TIMER_BTN_Y, RESET_BTN_X + RESET_BTN_W - 1,
            TIMER_BTN_Y + BTN_H - 1)) {
        s_pressed_button = BTN_RESET;
        reset_timer();
        return;
    }

    if (s_timer_state != TIMER_RUNNING &&
        hit(x, y, BACK_X, BACK_Y, BACK_X + BACK_W - 1,
            BACK_Y + BACK_H - 1)) {
        s_pressed_button = BTN_BACK;
    }
}

static bool settings_option_hit(int x, int y, int index)
{
    if (index < 0 || index >= SET_OPTION_COUNT) {
        return false;
    }

    const int row_y = SET_ROW_Y0 + index * SET_ROW_STEP;
    return hit(x, y, SET_LABEL_X - 8, row_y, RIGHT_X - 6,
               row_y + SET_ROW_H - 2);
}

static void settings_touch(int x, int y)
{
    if (hit(x, y, BACK_X, BACK_Y, BACK_X + BACK_W - 1, BACK_Y + BACK_H - 1)) {
        s_pressed_button = BTN_BACK;
        return;
    }

    for (int i = 0; i < SET_OPTION_COUNT; i++) {
        if (settings_option_hit(x, y, i)) {
            s_pressed_button = BTN_OPTION;
            s_pressed_row = i;
            return;
        }
    }
}

void app_run(void)
{
    load_config();
    load_recipes();
    reset_timer();

    for (;;) {
        if (hal_quit()) {
            return;
        }

        const uint32_t now = hal_ticks_ms();

        if (s_screen == SCREEN_TIMER) {
            timer_tick(now);
            anim_update(now);

            if (s_ghost_pending && now >= s_ghost_at_ms) {
                s_ghost_pending = false;
                hal_full_refresh();
            }
        }

        int tx = 0;
        int ty = 0;
        const bool touching = hal_touch_read(&tx, &ty);
        if (touching) {
            s_last_touch_x = tx;
            s_last_touch_y = ty;
        }
        const bool rising = touching && !s_touch_down;
        const bool falling = !touching && s_touch_down;
        s_touch_down = touching;

        if (rising) {
            s_pressed_row = -1;
            if (s_screen == SCREEN_LAUNCHER) {
                launcher_touch(tx, ty);
            } else if (s_screen == SCREEN_SETTINGS) {
                settings_touch(tx, ty);
            } else if (s_screen == SCREEN_EDITOR) {
                editor_touch(tx, ty);
            } else {
                timer_touch(tx, ty);
            }
        }

        if (falling) {
            if (s_screen == SCREEN_TIMER &&
                s_timer_state != TIMER_RUNNING &&
                s_pressed_button == BTN_BACK &&
                hit(s_last_touch_x, s_last_touch_y, BACK_X, BACK_Y,
                    BACK_X + BACK_W - 1, BACK_Y + BACK_H - 1)) {
                close_recipe();
            } else if (s_screen == SCREEN_SETTINGS &&
                       s_pressed_button == BTN_BACK &&
                       hit(s_last_touch_x, s_last_touch_y, BACK_X, BACK_Y,
                           BACK_X + BACK_W - 1, BACK_Y + BACK_H - 1)) {
                close_settings();
            } else if (s_screen == SCREEN_SETTINGS &&
                       s_pressed_button == BTN_OPTION &&
                       settings_option_hit(s_last_touch_x, s_last_touch_y,
                                           s_pressed_row)) {
                option_toggle(s_pressed_row);
            } else if (s_screen == SCREEN_EDITOR &&
                       s_pressed_button == BTN_BACK &&
                       hit(s_last_touch_x, s_last_touch_y, BACK_X, BACK_Y,
                           BACK_X + BACK_W - 1, BACK_Y + BACK_H - 1)) {
                close_editor();
            } else if (s_screen == SCREEN_EDITOR &&
                       s_pressed_button == BTN_SAVE &&
                       hit(s_last_touch_x, s_last_touch_y, ED_SAVE_X, TOP_Y,
                           ED_SAVE_X + ED_SAVE_W - 1,
                           TOP_Y + TOP_H - 1)) {
                editor_save();
            } else if (s_screen == SCREEN_LAUNCHER &&
                       s_pressed_button == BTN_ADD &&
                       add_button_hit(s_last_touch_x, s_last_touch_y)) {
                open_editor(-1);
            } else if (s_screen == SCREEN_LAUNCHER &&
                       s_pressed_button == BTN_EDIT &&
                       edit_button_hit(s_last_touch_x, s_last_touch_y,
                                       s_pressed_row)) {
                open_editor(s_pressed_row);
            } else if (s_screen == SCREEN_LAUNCHER &&
                       s_pressed_button == BTN_START &&
                       start_button_hit(s_last_touch_x, s_last_touch_y,
                                        s_pressed_row)) {
                open_recipe(s_pressed_row);
            }
            s_pressed_button = BTN_NONE;
            s_pressed_row = -1;
        } else if (!touching) {
            s_pressed_button = BTN_NONE;
            s_pressed_row = -1;
        }

        if (s_power_off_requested) {
            run_power_off();
            return;
        }

        if (s_screen == SCREEN_LAUNCHER) {
            draw_launcher();
        } else if (s_screen == SCREEN_SETTINGS) {
            draw_settings();
        } else if (s_screen == SCREEN_EDITOR) {
            draw_editor();
        } else {
            draw_timer();
        }

        hal_present(s_fb);
    }
}
