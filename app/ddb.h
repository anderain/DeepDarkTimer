#pragma once

#include <stddef.h>
#include <stdint.h>

/*
 * dev.ddb — fixed-layout recipe file written by tools/website.
 *
 *   0       8   "DDT0001\0"
 *   8       8   recipe count, 7 ASCII digits zero padded + '\0'
 *   16      68*N  one record per recipe:
 *     +0    24  film, ASCII, NUL-terminated and NUL-padded (23 chars)
 *     +24   24  developer, same
 *     +48    4  develop  "MMSS"
 *     +52    4  stop     "MMSS"
 *     +56    4  fix      "MMSS"
 *     +60    4  wash aid "MMSS"
 *     +64    4  wash     "MMSS"
 *
 * Everything is ASCII text, so the file is endianness independent.
 */

#define DDB_MAX_RECIPES  20
#define DDB_NAME_BYTES   24
#define DDB_NAME_MAX     23
#define DDB_TIME_COUNT   5
#define DDB_TIME_BYTES   4
#define DDB_HEADER_BYTES 16
#define DDB_RECORD_BYTES (DDB_NAME_BYTES * 2 + DDB_TIME_BYTES * DDB_TIME_COUNT)
#define DDB_FILE_MAX     (DDB_HEADER_BYTES + DDB_RECORD_BYTES * DDB_MAX_RECIPES)

typedef enum {
    DDB_TIME_DEVELOP = 0,
    DDB_TIME_STOP,
    DDB_TIME_FIX,
    DDB_TIME_WASH_AID,
    DDB_TIME_WASH,
} ddb_time_slot_t;

typedef struct {
    char film[DDB_NAME_BYTES];
    char developer[DDB_NAME_BYTES];
    /* Total seconds per step, converted from the MMSS fields. */
    uint16_t seconds[DDB_TIME_COUNT];
} ddb_recipe_t;

typedef enum {
    DDB_OK = 0,
    DDB_ERR_MAGIC,
    DDB_ERR_COUNT,
    DDB_ERR_LENGTH,
    DDB_ERR_NAME,
    DDB_ERR_TIME,
} ddb_result_t;

/* Parse a complete dev.ddb image.  On DDB_OK writes up to `cap` recipes
 * and stores the count in *count.  Never reads past `len`. */
ddb_result_t ddb_parse(const uint8_t *data, size_t len, ddb_recipe_t *out,
                       int cap, int *count);

/* Serialise up to DDB_MAX_RECIPES recipes into the fixed dev.ddb layout.
 * Names must be printable ASCII, NUL-terminated within 24 bytes; times
 * must fit 00:00..99:59.  Returns DDB_ERR_LENGTH when `cap` is too small. */
ddb_result_t ddb_encode(const ddb_recipe_t *recipes, int count,
                        uint8_t *buf, size_t cap, size_t *out_len);
