#include "i18n.h"

#include "fusion_glyphs.h"
#include "fusion_text.h"

typedef struct {
    const uint8_t *indices;
    int count;
} zh_text_t;

#define ZH(arr) { arr, (int)(sizeof(arr) / sizeof((arr)[0])) }

/* Chinese strings, stored as glyph indices only — no UTF-8, no codepoint
 * table lookups.  Order must match i18n_id_t. */
static const uint8_t s_zh_back[] = { FUSION_G_FAN, FUSION_G_HUI };
static const uint8_t s_zh_develop[] = { FUSION_G_XIAN, FUSION_G_YING };
static const uint8_t s_zh_stop[] = { FUSION_G_TING, FUSION_G_XIAN };
static const uint8_t s_zh_fix[] = { FUSION_G_DING, FUSION_G_YING };
static const uint8_t s_zh_wash_aid[] = { FUSION_G_SHUI, FUSION_G_XI, FUSION_G_CU,
                                         FUSION_G_JIN };
static const uint8_t s_zh_wash[] = { FUSION_G_SHUI, FUSION_G_XI };
static const uint8_t s_zh_start[] = { FUSION_G_KAI, FUSION_G_SHI };
static const uint8_t s_zh_pause[] = { FUSION_G_ZAN, FUSION_G_TING };
static const uint8_t s_zh_resume[] = { FUSION_G_JI, FUSION_G_XU };
static const uint8_t s_zh_next[] = { FUSION_G_XIA, FUSION_G_YI, FUSION_G_BU };
static const uint8_t s_zh_reset[] = { FUSION_G_ZHONG, FUSION_G_ZHI };
static const uint8_t s_zh_recipes[] = { FUSION_G_FANG, FUSION_G_AN };
static const uint8_t s_zh_add_recipe[] = { FUSION_G_TIAN, FUSION_G_JIA,
                                           FUSION_G_FANG, FUSION_G_AN };
static const uint8_t s_zh_power_off[] = { FUSION_G_GUAN, FUSION_G_JI2 };
static const uint8_t s_zh_prev_page[] = { FUSION_G_SHANG, FUSION_G_YI, FUSION_G_YE };
static const uint8_t s_zh_next_page[] = { FUSION_G_XIA, FUSION_G_YI, FUSION_G_YE };
static const uint8_t s_zh_no_card[] = { FUSION_G_WU, FUSION_G_KA };
static const uint8_t s_zh_no_recipes[] = { FUSION_G_WU, FUSION_G_FANG, FUSION_G_AN };
static const uint8_t s_zh_edit[] = { FUSION_G_BIAN, FUSION_G_JI3 };
static const uint8_t s_zh_settings[] = { FUSION_G_SHE, FUSION_G_ZHI };
static const uint8_t s_zh_tank_animation[] = {
    FUSION_G_CHONG, FUSION_G_XI, FUSION_G_GUAN2, FUSION_G_DONG, FUSION_G_HUA,
};
static const uint8_t s_zh_shake_alert[] = {
    FUSION_G_YAO, FUSION_G_DONG, FUSION_G_TI, FUSION_G_SHI2, FUSION_G_YIN,
};
static const uint8_t s_zh_stage_alert[] = {
    FUSION_G_JIE, FUSION_G_SHU, FUSION_G_TI, FUSION_G_SHI2, FUSION_G_YIN,
};
static const uint8_t s_zh_on[] = { FUSION_G_KAI };
static const uint8_t s_zh_off[] = { FUSION_G_GUAN };
static const uint8_t s_zh_new_recipe[] = {
    FUSION_G_XIN, FUSION_G_JIAN, FUSION_G_PEI, FUSION_G_FANG,
};
static const uint8_t s_zh_edit_recipe[] = {
    FUSION_G_BIAN, FUSION_G_JI3, FUSION_G_PEI, FUSION_G_FANG,
};
static const uint8_t s_zh_film[] = { FUSION_G_JIAO, FUSION_G_PIAN };
static const uint8_t s_zh_developer[] = {
    FUSION_G_XIAN, FUSION_G_YING, FUSION_G_YE2,
};
static const uint8_t s_zh_save[] = { FUSION_G_BAO, FUSION_G_CUN };
static const uint8_t s_zh_save_failed[] = {
    FUSION_G_BAO, FUSION_G_CUN, FUSION_G_SHI3, FUSION_G_BAI,
};
static const uint8_t s_zh_minutes[] = { FUSION_G_FEN, FUSION_G_ZHONG2 };
static const uint8_t s_zh_seconds[] = { FUSION_G_MIAO };

static const zh_text_t s_zh[I18N_COUNT] = {
    [I18N_BACK] = ZH(s_zh_back),
    [I18N_DEVELOP] = ZH(s_zh_develop),
    [I18N_STOP] = ZH(s_zh_stop),
    [I18N_FIX] = ZH(s_zh_fix),
    [I18N_WASH_AID] = ZH(s_zh_wash_aid),
    [I18N_WASH] = ZH(s_zh_wash),
    [I18N_START] = ZH(s_zh_start),
    [I18N_PAUSE] = ZH(s_zh_pause),
    [I18N_RESUME] = ZH(s_zh_resume),
    [I18N_NEXT] = ZH(s_zh_next),
    [I18N_RESET] = ZH(s_zh_reset),
    [I18N_RECIPES] = ZH(s_zh_recipes),
    [I18N_ADD_RECIPE] = ZH(s_zh_add_recipe),
    [I18N_POWER_OFF] = ZH(s_zh_power_off),
    [I18N_PREV_PAGE] = ZH(s_zh_prev_page),
    [I18N_NEXT_PAGE] = ZH(s_zh_next_page),
    [I18N_NO_CARD] = ZH(s_zh_no_card),
    [I18N_NO_RECIPES] = ZH(s_zh_no_recipes),
    [I18N_EDIT] = ZH(s_zh_edit),
    [I18N_SETTINGS] = ZH(s_zh_settings),
    [I18N_TANK_ANIMATION] = ZH(s_zh_tank_animation),
    [I18N_SHAKE_ALERT] = ZH(s_zh_shake_alert),
    [I18N_STAGE_ALERT] = ZH(s_zh_stage_alert),
    [I18N_ON] = ZH(s_zh_on),
    [I18N_OFF] = ZH(s_zh_off),
    [I18N_NEW_RECIPE] = ZH(s_zh_new_recipe),
    [I18N_EDIT_RECIPE] = ZH(s_zh_edit_recipe),
    [I18N_FILM] = ZH(s_zh_film),
    [I18N_DEVELOPER] = ZH(s_zh_developer),
    [I18N_SAVE] = ZH(s_zh_save),
    [I18N_SAVE_FAILED] = ZH(s_zh_save_failed),
    [I18N_MINUTES] = ZH(s_zh_minutes),
    [I18N_SECONDS] = ZH(s_zh_seconds),
};

static const char *const s_en[I18N_COUNT] = {
    [I18N_BACK] = "Back",
    [I18N_DEVELOP] = "Develop",
    [I18N_STOP] = "Stop",
    [I18N_FIX] = "Fix",
    [I18N_WASH_AID] = "Wash Aid",
    [I18N_WASH] = "Wash",
    [I18N_START] = "Start",
    [I18N_PAUSE] = "Pause",
    [I18N_RESUME] = "Resume",
    [I18N_NEXT] = "Next",
    [I18N_RESET] = "Reset",
    [I18N_RECIPES] = "Recipes",
    [I18N_ADD_RECIPE] = "Add recipe",
    [I18N_POWER_OFF] = "Power off",
    [I18N_PREV_PAGE] = "Prev",
    [I18N_NEXT_PAGE] = "Next",
    [I18N_NO_CARD] = "No SD card",
    [I18N_NO_RECIPES] = "No recipes",
    [I18N_EDIT] = "Edit",
    [I18N_SETTINGS] = "Settings",
    [I18N_TANK_ANIMATION] = "Tank animation",
    [I18N_SHAKE_ALERT] = "Shake alert sound",
    [I18N_STAGE_ALERT] = "Stage alert sound",
    [I18N_ON] = "On",
    [I18N_OFF] = "Off",
    [I18N_NEW_RECIPE] = "New recipe",
    [I18N_EDIT_RECIPE] = "Edit recipe",
    [I18N_FILM] = "Film",
    [I18N_DEVELOPER] = "Developer",
    [I18N_SAVE] = "Save",
    [I18N_SAVE_FAILED] = "Save failed",
    [I18N_MINUTES] = "Minutes",
    [I18N_SECONDS] = "Seconds",
};

static int s_lang = I18N_EN;

void i18n_set(int lang)
{
    s_lang = (lang == I18N_ZH) ? I18N_ZH : I18N_EN;
}

int i18n_get(void)
{
    return s_lang;
}

void i18n_toggle(void)
{
    s_lang = (s_lang == I18N_EN) ? I18N_ZH : I18N_EN;
}

int i18n_width(i18n_id_t id)
{
    if (id < 0 || id >= I18N_COUNT) {
        return 0;
    }
    if (s_lang == I18N_ZH) {
        return fusion_index_text_width(s_zh[id].indices, s_zh[id].count);
    }
    return fusion_text_width(s_en[id]);
}

int i18n_draw(uint8_t *fb, int x, int y, i18n_id_t id, int color)
{
    if (id < 0 || id >= I18N_COUNT) {
        return 0;
    }
    if (s_lang == I18N_ZH) {
        return fusion_draw_index_text(fb, x, y, s_zh[id].indices,
                                      s_zh[id].count, color);
    }
    return fusion_draw_text(fb, x, y, s_en[id], color);
}
