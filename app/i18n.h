#pragma once

#include <stdint.h>

/*
 * UI strings for the launcher and timer.
 *
 * English strings are UTF-8 literals; Chinese strings are arrays of
 * glyph indices from app/fusion_glyphs.h.  Callers only use
 * i18n_width()/i18n_draw(), so both languages behave identically.
 */

typedef enum {
    I18N_BACK = 0,
    I18N_DEVELOP,
    I18N_STOP,
    I18N_FIX,
    I18N_WASH_AID,
    I18N_WASH,
    I18N_START,
    I18N_PAUSE,
    I18N_RESUME,
    I18N_NEXT,
    I18N_RESET,
    I18N_RECIPES,
    I18N_ADD_RECIPE,
    I18N_POWER_OFF,
    I18N_PREV_PAGE,
    I18N_NEXT_PAGE,
    I18N_NO_CARD,
    I18N_NO_RECIPES,
    I18N_EDIT,
    I18N_SETTINGS,
    I18N_TANK_ANIMATION,
    I18N_SHAKE_ALERT,
    I18N_STAGE_ALERT,
    I18N_ON,
    I18N_OFF,
    I18N_NEW_RECIPE,
    I18N_EDIT_RECIPE,
    I18N_FILM,
    I18N_DEVELOPER,
    I18N_SAVE,
    I18N_SAVE_FAILED,
    I18N_MINUTES,
    I18N_SECONDS,
    I18N_COUNT
} i18n_id_t;

#define I18N_EN 0
#define I18N_ZH 1

void i18n_set(int lang);
int i18n_get(void);
void i18n_toggle(void);

int i18n_width(i18n_id_t id);
int i18n_draw(uint8_t *fb, int x, int y, i18n_id_t id, int color);
