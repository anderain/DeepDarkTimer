import assert from 'node:assert/strict'
import test from 'node:test'

import {
  DDB_HEADER_BYTES,
  DDB_MAX_RECIPES,
  DDB_NAME_MAX,
  DDB_RECIPE_BYTES,
  createRecipe,
  decodeDdb,
  defaultRecipes,
  encodeDdb,
  formatTime,
  isValidTime,
  sanitizeAscii,
  type DdbRecipe,
} from '../app/utils/ddb.ts'

const ascii = (bytes: Uint8Array, from: number, length: number) =>
  String.fromCharCode(...bytes.slice(from, from + length))

const manyRecipes = (count: number): DdbRecipe[] =>
  Array.from({ length: count }, (_, index) =>
    createRecipe({
      film: `Film ${String(index + 1).padStart(2, '0')}`,
      developer: 'D76 (Stock)',
    }),
  )

test('header and single record follow the documented layout', () => {
  const bytes = encodeDdb(defaultRecipes())

  assert.equal(bytes.length, DDB_HEADER_BYTES + DDB_RECIPE_BYTES)
  assert.equal(ascii(bytes, 0, 8), 'DDT0001\0')
  assert.equal(ascii(bytes, 8, 8), '0000001\0')
  assert.equal(ascii(bytes, 16, 13), 'Fomapan R100\0')
  assert.equal(ascii(bytes, 40, 12), 'D76 (Stock)\0')
  assert.equal(ascii(bytes, 64, 20), '10000100050002001030')
})

test('record count is zero padded to seven digits plus NUL', () => {
  const bytes = encodeDdb(manyRecipes(DDB_MAX_RECIPES))

  assert.equal(bytes.length, DDB_HEADER_BYTES + DDB_RECIPE_BYTES * DDB_MAX_RECIPES)
  assert.equal(bytes.length, 16 + 68 * DDB_MAX_RECIPES)
  assert.equal(bytes.length, 1376)
  assert.equal(ascii(bytes, 8, 8), '0000020\0')
})

test('round trip keeps names and times intact', () => {
  const source = manyRecipes(DDB_MAX_RECIPES)
  source[0]!.film = 'X'.repeat(DDB_NAME_MAX)
  source[0]!.developer = 'A B C ! ~'
  source[1]!.times.wash = '9959'

  const result = decodeDdb(encodeDdb(source))
  assert.equal(result.ok, true)
  if (!result.ok) return

  assert.equal(result.recipes.length, DDB_MAX_RECIPES)
  assert.deepEqual(result.recipes, source)
  assert.equal(result.recipes[1]!.times.wash, '9959')
})

test('empty recipe list is a valid 16 byte file', () => {
  const bytes = encodeDdb([])
  assert.equal(bytes.length, 16)
  assert.equal(ascii(bytes, 8, 8), '0000000\0')

  const result = decodeDdb(bytes)
  assert.equal(result.ok, true)
  if (result.ok) assert.deepEqual(result.recipes, [])
})

test('encoder refuses more than twenty recipes', () => {
  assert.throws(() => encodeDdb(manyRecipes(DDB_MAX_RECIPES + 1)))
})

test('encoder refuses malformed times', () => {
  const recipe = createRecipe({ film: 'A' })
  recipe.times.stop = '0060'
  assert.throws(() => encodeDdb([recipe]))
})

test('decoder rejects a truncated header', () => {
  const result = decodeDdb(new Uint8Array(4))
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'tooShort')
})

test('decoder rejects a wrong magic', () => {
  const bytes = encodeDdb(defaultRecipes())
  bytes[0] = 'X'.charCodeAt(0)
  const result = decodeDdb(bytes)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'magic')
})

test('decoder rejects a malformed count field', () => {
  const bytes = encodeDdb(defaultRecipes())
  bytes[8] = 'x'.charCodeAt(0)
  const result = decodeDdb(bytes)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'countFormat')
})

test('decoder rejects more than twenty recipes', () => {
  const bytes = encodeDdb([])
  const huge = new Uint8Array(bytes.length + DDB_RECIPE_BYTES)
  huge.set(bytes)
  huge.set('0000021\0'.split('').map((ch) => ch.charCodeAt(0)), 8)
  const result = decodeDdb(huge)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'countRange')
})

test('decoder rejects a length that disagrees with the count', () => {
  const bytes = encodeDdb(defaultRecipes())
  const result = decodeDdb(bytes.slice(0, bytes.length - 1))
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'length')
})

test('decoder rejects a name without NUL terminator', () => {
  const bytes = encodeDdb(defaultRecipes())
  bytes.fill(0x41, 16, 40)
  const result = decodeDdb(bytes)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'nameNotTerminated')
})

test('decoder rejects non-ASCII bytes inside a name', () => {
  const bytes = encodeDdb(defaultRecipes())
  bytes[16] = 0xc3
  bytes[17] = 0xa9
  const result = decodeDdb(bytes)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'nameNotAscii')
})

test('decoder rejects non-digit time fields', () => {
  const bytes = encodeDdb(defaultRecipes())
  bytes[64] = '-'.charCodeAt(0)
  const result = decodeDdb(bytes)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'timeFormat')
})

test('decoder rejects seconds above 59', () => {
  const bytes = encodeDdb(defaultRecipes())
  bytes.set('1060'.split('').map((ch) => ch.charCodeAt(0)), 64)
  const result = decodeDdb(bytes)
  assert.equal(result.ok, false)
  if (!result.ok) assert.equal(result.error.code, 'timeRange')
})

test('sanitizeAscii keeps printable ASCII and trims to 23 characters', () => {
  assert.equal(sanitizeAscii('abc'), 'abc')
  assert.equal(sanitizeAscii('a\tb\nc'), 'abc')
  assert.equal(sanitizeAscii('café'), 'caf')
  assert.equal(sanitizeAscii('中文'), '')
  assert.equal(sanitizeAscii('x'.repeat(40)).length, DDB_NAME_MAX)
})

test('time validation and formatting', () => {
  assert.equal(isValidTime('0000'), true)
  assert.equal(isValidTime('0059'), true)
  assert.equal(isValidTime('0060'), false)
  assert.equal(isValidTime('12'), false)
  assert.equal(formatTime('1030'), '10:30')
})
