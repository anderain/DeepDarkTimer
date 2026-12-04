#include "ddt_cfg.h"

#include <stdio.h>
#include <string.h>

static const char *skip_ws(const char *p, const char *end)
{
    while (p < end && (*p == ' ' || *p == '\t')) {
        p++;
    }
    return p;
}

static const char *trim_right(const char *start, const char *end)
{
    while (end > start &&
           (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) {
        end--;
    }
    return end;
}

static bool key_is(const char *key, size_t len, const char *name)
{
    return strlen(name) == len && memcmp(key, name, len) == 0;
}

static bool value_is(const char *value, size_t len, const char *text)
{
    return strlen(text) == len && memcmp(value, text, len) == 0;
}

static bool parse_bool(const char *value, size_t len, bool *out)
{
    if (len != 1 || (value[0] != '0' && value[0] != '1')) {
        return false;
    }
    *out = value[0] == '1';
    return true;
}

static void parse_line(const char *start, const char *end, ddt_cfg_t *cfg)
{
    const char *eq = memchr(start, '=', (size_t)(end - start));
    if (eq == NULL) {
        return;
    }

    const char *key = skip_ws(start, eq);
    const char *key_end = trim_right(key, eq);
    const size_t key_len = (size_t)(key_end - key);

    if (key_len == 0) {
        return;
    }

    const char *value = skip_ws(eq + 1, end);
    const char *value_end = trim_right(value, end);
    const size_t value_len = (size_t)(value_end - value);

    if (key_is(key, key_len, "tank_animation")) {
        bool v;
        if (parse_bool(value, value_len, &v)) {
            cfg->tank_animation = v;
        }
    } else if (key_is(key, key_len, "shake_alert_sound")) {
        bool v;
        if (parse_bool(value, value_len, &v)) {
            cfg->shake_alert_sound = v;
        }
    } else if (key_is(key, key_len, "stage_alert_sound")) {
        bool v;
        if (parse_bool(value, value_len, &v)) {
            cfg->stage_alert_sound = v;
        }
    } else if (key_is(key, key_len, "ui_language")) {
        if (value_is(value, value_len, "zh-cn") ||
            value_is(value, value_len, "zh")) {
            cfg->ui_language = DDT_LANG_ZH;
        } else if (value_is(value, value_len, "en")) {
            cfg->ui_language = DDT_LANG_EN;
        }
    }
}

void ddt_cfg_defaults(ddt_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    cfg->tank_animation = true;
    cfg->shake_alert_sound = true;
    cfg->stage_alert_sound = true;
    cfg->ui_language = DDT_LANG_EN;
}

void ddt_cfg_parse(const char *data, size_t len, ddt_cfg_t *cfg)
{
    if (data == NULL || cfg == NULL) {
        return;
    }

    size_t pos = 0;

    while (pos < len) {
        const size_t start = pos;

        while (pos < len && data[pos] != '\n') {
            pos++;
        }

        parse_line(data + start, data + pos, cfg);

        if (pos < len) {
            pos++;
        }
    }
}

int ddt_cfg_format(const ddt_cfg_t *cfg, char *buf, size_t cap)
{
    if (cfg == NULL || buf == NULL || cap == 0) {
        return -1;
    }

    const char *lang = (cfg->ui_language == DDT_LANG_ZH) ? "zh-cn" : "en";
    const int n = snprintf(buf, cap,
                           "tank_animation=%d\n"
                           "shake_alert_sound=%d\n"
                           "stage_alert_sound=%d\n"
                           "ui_language=%s\n",
                           cfg->tank_animation ? 1 : 0,
                           cfg->shake_alert_sound ? 1 : 0,
                           cfg->stage_alert_sound ? 1 : 0, lang);

    if (n < 0 || (size_t)n >= cap) {
        return -1;
    }
    return n;
}
