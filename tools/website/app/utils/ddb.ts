/*
 * dev.ddb — fixed-layout ASCII recipe file for DeepDarkTimer.
 *
 *   offset  size   content
 *   0       8      "DDT0001\0"            version tag
 *   8       8      zero-padded count + \0  e.g. "0000010\0"
 *   16      68*N   one record per recipe:
 *     +0    24     film, ASCII, NUL-terminated and NUL-padded
 *     +24   24     developer, same layout
 *     +48   4      develop   "MMSS"
 *     +52   4      stop      "MMSS"
 *     +56   4      fix       "MMSS"
 *     +60   4      wash aid  "MMSS"
 *     +64   4      wash      "MMSS"
 *
 * Every field is ASCII text, so the format is endianness- and
 * alignment-independent: a file written by the browser parses the same
 * way on the ESP32-S3.
 */

export const DDB_MAGIC = 'DDT0001'
export const DDB_MAGIC_BYTES = 8
export const DDB_COUNT_BYTES = 8
export const DDB_NAME_BYTES = 24
export const DDB_NAME_MAX = DDB_NAME_BYTES - 1
export const DDB_TIME_BYTES = 4
export const DDB_MAX_RECIPES = 20

export const DDB_TIME_FIELDS = ['develop', 'stop', 'fix', 'washAid', 'wash'] as const
export type TimeField = (typeof DDB_TIME_FIELDS)[number]

export const DDB_HEADER_BYTES = DDB_MAGIC_BYTES + DDB_COUNT_BYTES
export const DDB_RECIPE_BYTES = DDB_NAME_BYTES * 2 + DDB_TIME_BYTES * DDB_TIME_FIELDS.length

export interface DdbRecipe {
  film: string
  developer: string
  /** Four ASCII digits, `MMSS`, e.g. `1030` for 10:30. */
  times: Record<TimeField, string>
}

export type DdbErrorCode =
  | 'tooShort'
  | 'magic'
  | 'countFormat'
  | 'countRange'
  | 'length'
  | 'nameNotTerminated'
  | 'nameNotAscii'
  | 'timeFormat'
  | 'timeRange'

export interface DdbDecodeError {
  code: DdbErrorCode
  /** Human-independent hint, e.g. "recipe 3, field film". */
  detail?: string
}

export type DdbDecodeResult =
  | { ok: true; recipes: DdbRecipe[] }
  | { ok: false; error: DdbDecodeError }

export const DDB_DEFAULT_TIMES: Record<TimeField, string> = {
  develop: '1000',
  stop: '0100',
  fix: '0500',
  washAid: '0200',
  wash: '1030',
}

export function createRecipe(overrides: Partial<DdbRecipe> = {}): DdbRecipe {
  return {
    film: overrides.film ?? '',
    developer: overrides.developer ?? '',
    times: { ...DDB_DEFAULT_TIMES, ...(overrides.times ?? {}) },
  }
}

export function defaultRecipes(): DdbRecipe[] {
  return [createRecipe({ film: 'Fomapan R100', developer: 'D76 (Stock)' })]
}

/* ── field helpers ─────────────────────────────────────────────────────── */

export function isPrintableAsciiChar(ch: string): boolean {
  if (ch.length !== 1) return false
  const code = ch.charCodeAt(0)
  return code >= 0x20 && code <= 0x7e
}

/** Keep printable ASCII only, never longer than `max` characters. */
export function sanitizeAscii(value: string, max: number = DDB_NAME_MAX): string {
  let out = ''
  for (const ch of value) {
    if (out.length >= max) break
    if (isPrintableAsciiChar(ch)) out += ch
  }
  return out
}

export function isValidName(value: string): boolean {
  return value.length <= DDB_NAME_MAX && Array.from(value).every(isPrintableAsciiChar)
}

/** `MMSS`: four digits, seconds 00–59. */
export function isValidTime(value: string): boolean {
  if (!/^\d{4}$/.test(value)) return false
  return Number(value.slice(2, 4)) < 60
}

export function formatTime(value: string): string {
  if (!/^\d{4}$/.test(value)) return value
  return `${value.slice(0, 2)}:${value.slice(2, 4)}`
}

export function recipeByteSize(count: number): number {
  return DDB_HEADER_BYTES + DDB_RECIPE_BYTES * count
}

/* ── encode ────────────────────────────────────────────────────────────── */

function writeAscii(target: Uint8Array, offset: number, text: string, fieldSize: number): void {
  for (let i = 0; i < fieldSize; i++) {
    target[offset + i] = i < text.length ? text.charCodeAt(i) : 0
  }
}

function writeName(target: Uint8Array, offset: number, name: string): void {
  if (!isValidName(name)) {
    throw new Error(`invalid name: ${JSON.stringify(name)}`)
  }
  writeAscii(target, offset, name, DDB_NAME_BYTES)
}

/**
 * Serialise recipes into the fixed dev.ddb layout.
 * Throws when the input cannot be represented (too many recipes, non-ASCII
 * name, malformed time) — callers validate first, this is a safety net.
 */
export function encodeDdb(recipes: readonly DdbRecipe[]): Uint8Array {
  if (recipes.length > DDB_MAX_RECIPES) {
    throw new Error(`too many recipes: ${recipes.length}`)
  }

  const out = new Uint8Array(recipeByteSize(recipes.length))
  writeAscii(out, 0, DDB_MAGIC, DDB_MAGIC_BYTES)
  writeAscii(out, DDB_MAGIC_BYTES, String(recipes.length).padStart(7, '0'), DDB_COUNT_BYTES)

  let offset = DDB_HEADER_BYTES
  for (const recipe of recipes) {
    writeName(out, offset, recipe.film)
    offset += DDB_NAME_BYTES
    writeName(out, offset, recipe.developer)
    offset += DDB_NAME_BYTES

    for (const field of DDB_TIME_FIELDS) {
      const value = recipe.times[field]
      if (!isValidTime(value)) {
        throw new Error(`invalid time ${field}: ${JSON.stringify(value)}`)
      }
      writeAscii(out, offset, value, DDB_TIME_BYTES)
      offset += DDB_TIME_BYTES
    }
  }

  return out
}

/* ── decode ────────────────────────────────────────────────────────────── */

function readAscii(bytes: Uint8Array, offset: number, length: number): string {
  let out = ''
  for (let i = 0; i < length; i++) out += String.fromCharCode(bytes[offset + i]!)
  return out
}

function fail(code: DdbErrorCode, detail?: string): DdbDecodeResult {
  return { ok: false, error: { code, detail } }
}

/** Parse a dev.ddb byte image. Never throws on malformed input. */
export function decodeDdb(bytes: Uint8Array): DdbDecodeResult {
  if (bytes.length < DDB_HEADER_BYTES) return fail('tooShort')

  const magic = readAscii(bytes, 0, DDB_MAGIC_BYTES)
  if (magic !== `${DDB_MAGIC}\0`) return fail('magic', `header=${JSON.stringify(magic)}`)

  const countField = readAscii(bytes, DDB_MAGIC_BYTES, DDB_COUNT_BYTES)
  if (!/^\d{7}\0$/.test(countField)) return fail('countFormat', `count=${JSON.stringify(countField)}`)

  const count = Number(countField.slice(0, 7))
  if (count > DDB_MAX_RECIPES) return fail('countRange', `count=${count}`)

  if (bytes.length !== recipeByteSize(count)) {
    return fail('length', `expected=${recipeByteSize(count)} actual=${bytes.length}`)
  }

  const recipes: DdbRecipe[] = []
  let offset = DDB_HEADER_BYTES

  for (let index = 0; index < count; index++) {
    const names: string[] = []

    for (const label of ['film', 'developer'] as const) {
      let end = -1
      for (let i = 0; i < DDB_NAME_BYTES; i++) {
        const byte = bytes[offset + i]!
        if (byte === 0) {
          end = i
          break
        }
      }
      if (end < 0) return fail('nameNotTerminated', `recipe ${index + 1}, ${label}`)

      let name = ''
      for (let i = 0; i < end; i++) {
        const byte = bytes[offset + i]!
        if (byte < 0x20 || byte > 0x7e) {
          return fail('nameNotAscii', `recipe ${index + 1}, ${label}, byte 0x${byte.toString(16)}`)
        }
        name += String.fromCharCode(byte)
      }
      names.push(name)
      offset += DDB_NAME_BYTES
    }

    const times = {} as Record<TimeField, string>
    for (const field of DDB_TIME_FIELDS) {
      const value = readAscii(bytes, offset, DDB_TIME_BYTES)
      if (!/^\d{4}$/.test(value)) {
        return fail('timeFormat', `recipe ${index + 1}, ${field}=${JSON.stringify(value)}`)
      }
      if (Number(value.slice(2, 4)) > 59) {
        return fail('timeRange', `recipe ${index + 1}, ${field}=${value}`)
      }
      times[field] = value
      offset += DDB_TIME_BYTES
    }

    recipes.push({ film: names[0]!, developer: names[1]!, times })
  }

  return { ok: true, recipes }
}

/** Shape guard for recipes restored from localStorage. */
export function isDdbRecipe(value: unknown): value is DdbRecipe {
  if (typeof value !== 'object' || value === null) return false
  const candidate = value as Partial<DdbRecipe>
  if (typeof candidate.film !== 'string' || typeof candidate.developer !== 'string') return false
  if (typeof candidate.times !== 'object' || candidate.times === null) return false
  const times = candidate.times as Record<string, unknown>
  return DDB_TIME_FIELDS.every((field) => typeof times[field] === 'string')
}
