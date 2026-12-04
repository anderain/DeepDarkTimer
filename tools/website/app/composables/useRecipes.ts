import {
  DDB_MAX_RECIPES,
  DDB_RECIPE_BYTES,
  DDB_HEADER_BYTES,
  DDB_TIME_FIELDS,
  createRecipe,
  defaultRecipes,
  isDdbRecipe,
  isValidName,
  isValidTime,
  type DdbRecipe,
  type TimeField,
} from '~/utils/ddb'

const STORAGE_KEY = 'ddt.recipes.v1'

export interface RecipeIssue {
  index: number
  field: 'film' | 'developer' | TimeField
}

export interface EditorStatus {
  tone: 'ok' | 'error'
  key: string
  params?: Record<string, unknown>
}

export function useRecipes() {
  const recipes = useState<DdbRecipe[]>('ddt-recipes', () => defaultRecipes())
  const activeIndex = useState<number>('ddt-active-index', () => 0)
  const status = useState<EditorStatus | null>('ddt-status', () => null)
  const restored = useState<boolean>('ddt-recipes-restored', () => false)

  if (import.meta.client && !restored.value) {
    restored.value = true

    try {
      const raw = window.localStorage.getItem(STORAGE_KEY)
      if (raw) {
        const parsed: unknown = JSON.parse(raw)
        if (
          Array.isArray(parsed) &&
          parsed.length <= DDB_MAX_RECIPES &&
          parsed.every(isDdbRecipe)
        ) {
          recipes.value = parsed
        }
      }
    } catch {
      /* corrupt storage: fall back to defaults */
    }

    watch(
      recipes,
      (value) => {
        try {
          window.localStorage.setItem(STORAGE_KEY, JSON.stringify(value))
        } catch {
          /* private mode / quota: editing still works in memory */
        }
      },
      { deep: true },
    )
  }

  const active = computed<DdbRecipe | undefined>(() => recipes.value[activeIndex.value])

  const issues = computed<RecipeIssue[]>(() => {
    const list: RecipeIssue[] = []
    recipes.value.forEach((recipe, index) => {
      if (!isValidName(recipe.film)) list.push({ index, field: 'film' })
      if (!isValidName(recipe.developer)) list.push({ index, field: 'developer' })
      for (const field of DDB_TIME_FIELDS) {
        if (!isValidTime(recipe.times[field])) list.push({ index, field })
      }
    })
    return list
  })

  const activeIssues = computed(() =>
    issues.value.filter((issue) => issue.index === activeIndex.value),
  )

  const canExport = computed(
    () => issues.value.length === 0 && recipes.value.length <= DDB_MAX_RECIPES,
  )

  const byteSize = computed(() => DDB_HEADER_BYTES + DDB_RECIPE_BYTES * recipes.value.length)

  const canAdd = computed(() => recipes.value.length < DDB_MAX_RECIPES)

  function setStatus(next: EditorStatus | null) {
    status.value = next
  }

  function select(index: number) {
    if (index >= 0 && index < recipes.value.length) activeIndex.value = index
  }

  function addRecipe() {
    if (!canAdd.value) return
    recipes.value = [...recipes.value, createRecipe()]
    activeIndex.value = recipes.value.length - 1
    setStatus(null)
  }

  function duplicateRecipe(index: number) {
    const source = recipes.value[index]
    if (!source || !canAdd.value) return
    const copy = createRecipe({
      film: source.film,
      developer: source.developer,
      times: { ...source.times },
    })
    const next = [...recipes.value]
    next.splice(index + 1, 0, copy)
    recipes.value = next
    activeIndex.value = index + 1
    setStatus(null)
  }

  function removeRecipe(index: number) {
    if (recipes.value.length === 0) return
    const next = recipes.value.filter((_, i) => i !== index)
    recipes.value = next
    if (next.length === 0) activeIndex.value = 0
    else if (activeIndex.value >= next.length) activeIndex.value = next.length - 1
    setStatus(null)
  }

  function resetAll() {
    recipes.value = defaultRecipes()
    activeIndex.value = 0
    setStatus(null)
  }

  function replaceAll(next: DdbRecipe[]) {
    recipes.value = next.length > 0 ? next : defaultRecipes()
    activeIndex.value = 0
  }

  return {
    recipes,
    activeIndex,
    active,
    activeIssues,
    issues,
    canExport,
    canAdd,
    byteSize,
    status,
    setStatus,
    select,
    addRecipe,
    duplicateRecipe,
    removeRecipe,
    resetAll,
    replaceAll,
  }
}
