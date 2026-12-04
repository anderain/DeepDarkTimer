#include "ddb.h"

#include <stdio.h>
#include <string.h>

static int byte_is_digit(uint8_t c)
{
    return c >= '0' && c <= '9';
}

static int read_count(const uint8_t *data)
{
    int count = 0;

    for (int i = 0; i < 7; i++) {
        count = count * 10 + (int)(data[8 + i] - '0');
    }
    return count;
}

static int read_name(const uint8_t *field, char *out)
{
    int end = -1;

    for (int i = 0; i < DDB_NAME_BYTES; i++) {
        if (field[i] == 0) {
            end = i;
            break;
        }
    }
    if (end < 0) {
        return 0;
    }

    for (int i = 0; i < end; i++) {
        if (field[i] < 0x20 || field[i] > 0x7e) {
            return 0;
        }
        out[i] = (char)field[i];
    }
    out[end] = '\0';
    return 1;
}

static int read_time(const uint8_t *field, uint16_t *seconds)
{
    if (!byte_is_digit(field[0]) || !byte_is_digit(field[1]) ||
        !byte_is_digit(field[2]) || !byte_is_digit(field[3])) {
        return 0;
    }

    const int minutes = (field[0] - '0') * 10 + (field[1] - '0');
    const int secs = (field[2] - '0') * 10 + (field[3] - '0');

    if (secs > 59) {
        return 0;
    }

    *seconds = (uint16_t)(minutes * 60 + secs);
    return 1;
}

ddb_result_t ddb_parse(const uint8_t *data, size_t len, ddb_recipe_t *out,
                       int cap, int *count)
{
    if (data == NULL || out == NULL || count == NULL) {
        return DDB_ERR_LENGTH;
    }
    if (len < DDB_HEADER_BYTES) {
        return DDB_ERR_LENGTH;
    }
    if (memcmp(data, "DDT0001\0", 8) != 0) {
        return DDB_ERR_MAGIC;
    }

    for (int i = 0; i < 7; i++) {
        if (!byte_is_digit(data[8 + i])) {
            return DDB_ERR_COUNT;
        }
    }
    if (data[15] != 0) {
        return DDB_ERR_COUNT;
    }

    const int total = read_count(data);
    if (total < 0 || total > DDB_MAX_RECIPES || total > cap) {
        return DDB_ERR_COUNT;
    }
    if (len != (size_t)DDB_HEADER_BYTES + (size_t)DDB_RECORD_BYTES * (size_t)total) {
        return DDB_ERR_LENGTH;
    }

    size_t offset = DDB_HEADER_BYTES;

    for (int i = 0; i < total; i++) {
        ddb_recipe_t *recipe = &out[i];

        if (!read_name(data + offset, recipe->film)) {
            return DDB_ERR_NAME;
        }
        offset += DDB_NAME_BYTES;

        if (!read_name(data + offset, recipe->developer)) {
            return DDB_ERR_NAME;
        }
        offset += DDB_NAME_BYTES;

        for (int t = 0; t < DDB_TIME_COUNT; t++) {
            if (!read_time(data + offset, &recipe->seconds[t])) {
                return DDB_ERR_TIME;
            }
            offset += DDB_TIME_BYTES;
        }
    }

    *count = total;
    return DDB_OK;
}

static int write_name(uint8_t *field, const char *name)
{
    int end = -1;

    for (int i = 0; i < DDB_NAME_BYTES; i++) {
        const unsigned char c = (unsigned char)name[i];
        if (c == 0) {
            end = i;
            break;
        }
        if (c < 0x20 || c > 0x7e) {
            return 0;
        }
    }
    if (end < 0) {
        return 0;
    }

    memset(field, 0, DDB_NAME_BYTES);
    memcpy(field, name, (size_t)end);
    return 1;
}

static int write_time(uint8_t *field, uint16_t seconds)
{
    if (seconds > 99u * 60u + 59u) {
        return 0;
    }

    const unsigned minutes = seconds / 60u;
    const unsigned secs = seconds % 60u;

    field[0] = (uint8_t)('0' + minutes / 10u);
    field[1] = (uint8_t)('0' + minutes % 10u);
    field[2] = (uint8_t)('0' + secs / 10u);
    field[3] = (uint8_t)('0' + secs % 10u);
    return 1;
}

ddb_result_t ddb_encode(const ddb_recipe_t *recipes, int count,
                        uint8_t *buf, size_t cap, size_t *out_len)
{
    if (recipes == NULL || buf == NULL || count < 0 ||
        count > DDB_MAX_RECIPES) {
        return DDB_ERR_LENGTH;
    }

    const size_t need =
        DDB_HEADER_BYTES + (size_t)DDB_RECORD_BYTES * (size_t)count;
    if (cap < need) {
        return DDB_ERR_LENGTH;
    }

    memset(buf, 0, need);
    memcpy(buf, "DDT0001\0", 8);

    char count_text[8];
    snprintf(count_text, sizeof(count_text), "%07d", count);
    memcpy(buf + 8, count_text, 8);

    size_t offset = DDB_HEADER_BYTES;

    for (int i = 0; i < count; i++) {
        const ddb_recipe_t *recipe = &recipes[i];

        if (!write_name(buf + offset, recipe->film)) {
            return DDB_ERR_NAME;
        }
        offset += DDB_NAME_BYTES;

        if (!write_name(buf + offset, recipe->developer)) {
            return DDB_ERR_NAME;
        }
        offset += DDB_NAME_BYTES;

        for (int t = 0; t < DDB_TIME_COUNT; t++) {
            if (!write_time(buf + offset, recipe->seconds[t])) {
                return DDB_ERR_TIME;
            }
            offset += DDB_TIME_BYTES;
        }
    }

    if (out_len != NULL) {
        *out_len = need;
    }
    return DDB_OK;
}
