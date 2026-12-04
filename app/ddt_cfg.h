#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * ddt.cfg — tiny INI file in the SD root.
 *
 *   tank_animation=0
 *   shake_alert_sound=1
 *   stage_alert_sound=1
 *   ui_language=zh-cn
 *
 * Parsing is line based and deliberately forgiving: unknown keys, malformed
 * lines and invalid values are ignored, leaving the current value in place.
 * The file is ASCII and never larger than a few dozen bytes.
 */

typedef enum {
    DDT_LANG_EN = 0,
    DDT_LANG_ZH,
} ddt_lang_t;

typedef struct {
    bool       tank_animation;
    bool       shake_alert_sound;
    bool       stage_alert_sound;
    ddt_lang_t ui_language;
} ddt_cfg_t;

void ddt_cfg_defaults(ddt_cfg_t *cfg);

/* Apply the recognised keys in `data`.  Values that do not parse are
 * ignored; unknown keys and lines without '=' are ignored too. */
void ddt_cfg_parse(const char *data, size_t len, ddt_cfg_t *cfg);

/* Write the canonical four-line representation.  Returns the byte count
 * (without a NUL), or -1 when `cap` is too small. */
int ddt_cfg_format(const ddt_cfg_t *cfg, char *buf, size_t cap);
