<script setup lang="ts">
import type { DdbErrorCode } from '~/utils/ddb'

const { t } = useI18n()

const {
  recipes,
  activeIndex,
  active,
  activeIssues,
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
} = useRecipes()

const ERROR_KEYS: Record<DdbErrorCode, string> = {
  tooShort: 'editor.errorTooShort',
  magic: 'editor.errorMagic',
  countFormat: 'editor.errorCountFormat',
  countRange: 'editor.errorCountRange',
  length: 'editor.errorLength',
  nameNotTerminated: 'editor.errorNameNotTerminated',
  nameNotAscii: 'editor.errorNameNotAscii',
  timeFormat: 'editor.errorTimeFormat',
  timeRange: 'editor.errorTimeRange',
}

const activeRecipe = computed({
  get: () => recipes.value[activeIndex.value]!,
  set: (value) => {
    recipes.value[activeIndex.value] = value
  },
})

const statusMessage = computed(() => {
  if (!status.value) return ''
  return t(status.value.key, status.value.params ?? {})
})

function onExport() {
  if (!canExport.value) {
    setStatus({ tone: 'error', key: 'editor.invalid' })
    return
  }

  const bytes = encodeDdb(recipes.value)
  const blob = new Blob([bytes.buffer as ArrayBuffer], { type: 'application/octet-stream' })
  const url = URL.createObjectURL(blob)
  const anchor = document.createElement('a')
  anchor.href = url
  anchor.download = 'dev.ddb'
  document.body.appendChild(anchor)
  anchor.click()
  anchor.remove()
  window.setTimeout(() => URL.revokeObjectURL(url), 1000)
  setStatus({ tone: 'ok', key: 'editor.exported' })
}

function onImport(bytes: Uint8Array) {
  const result = decodeDdb(bytes)

  if (!result.ok) {
    setStatus({ tone: 'error', key: ERROR_KEYS[result.error.code] })
    return
  }

  replaceAll(result.recipes)
  setStatus({
    tone: 'ok',
    key: 'editor.imported',
    params: { count: result.recipes.length },
  })
}
</script>

<template>
  <section id="editor" class="border-t border-ink">
    <div class="mx-auto max-w-6xl px-4 py-12 sm:px-6 sm:py-16">
      <header class="mb-8 flex flex-wrap items-end justify-between gap-4">
        <div>
          <p class="label-xs">{{ t('editor.sectionLabel') }}</p>
          <h2 class="mt-2 text-2xl font-bold tracking-tight sm:text-3xl">
            {{ t('editor.title') }}
          </h2>
          <p class="mt-2 max-w-xl text-xs leading-relaxed text-ink-soft">
            {{ t('editor.subtitle') }}
          </p>
        </div>
        <p class="text-[10px] uppercase tracking-[0.16em] text-ink-soft">
          {{ t('editor.size', { count: recipes.length, bytes: byteSize }, recipes.length) }}
        </p>
      </header>

      <div class="grid items-start gap-6 lg:grid-cols-[250px_minmax(0,1fr)]">
        <EditorRecipeTabs
          :recipes="recipes"
          :active-index="activeIndex"
          :max="DDB_MAX_RECIPES"
          :can-add="canAdd"
          @select="select"
          @add="addRecipe"
          @duplicate="duplicateRecipe"
          @remove="removeRecipe"
          @reset="resetAll"
        />

        <div class="min-w-0 border border-ink">
          <EditorRecipeForm
            v-if="active"
            :key="activeIndex"
            v-model="activeRecipe"
            :index="activeIndex"
            :issues="activeIssues"
          />
          <p v-else class="p-6 text-xs text-ink-soft">{{ t('editor.empty') }}</p>

          <EditorFileActions
            :can-export="canExport"
            :count="recipes.length"
            :bytes="byteSize"
            @export="onExport"
            @import="onImport"
            @reset="resetAll"
          />
        </div>
      </div>

      <EditorStatusBanner
        v-if="status && statusMessage"
        class="mt-6"
        :tone="status.tone"
        :message="statusMessage"
        @dismiss="setStatus(null)"
      />
    </div>
  </section>
</template>
