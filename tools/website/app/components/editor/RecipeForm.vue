<script setup lang="ts">
import type { RecipeIssue } from '~/composables/useRecipes'
import { DDB_NAME_MAX, DDB_TIME_FIELDS, type DdbRecipe, type TimeField } from '~/utils/ddb'

const props = defineProps<{
  index: number
  issues: RecipeIssue[]
}>()

const recipe = defineModel<DdbRecipe>({ required: true })
const { t } = useI18n()

const film = computed({
  get: () => recipe.value.film,
  set: (value: string) => {
    recipe.value = { ...recipe.value, film: value }
  },
})

const developer = computed({
  get: () => recipe.value.developer,
  set: (value: string) => {
    recipe.value = { ...recipe.value, developer: value }
  },
})

function setTime(field: TimeField, value: string) {
  recipe.value = {
    ...recipe.value,
    times: { ...recipe.value.times, [field]: value },
  }
}

function isInvalid(field: RecipeIssue['field']) {
  return props.issues.some((issue) => issue.field === field)
}
</script>

<template>
  <section class="p-4 sm:p-6">
    <header class="flex items-baseline justify-between gap-3 border-b border-ink pb-3">
      <h3 class="truncate text-sm font-bold uppercase tracking-[0.14em]">
        {{ recipe.film || t('editor.untitled') }}
      </h3>
      <span class="shrink-0 text-[10px] tabular-nums text-ink-soft">
        #{{ String(props.index + 1).padStart(2, '0') }}
      </span>
    </header>

    <div class="mt-5 grid gap-4 sm:grid-cols-2">
      <EditorNameField
        :id="`film-${props.index}`"
        v-model="film"
        :label="t('editor.film')"
        :hint="t('editor.nameHint')"
        :placeholder="t('editor.filmPlaceholder')"
        :max="DDB_NAME_MAX"
        :invalid="isInvalid('film')"
      />

      <EditorNameField
        :id="`developer-${props.index}`"
        v-model="developer"
        :label="t('editor.developer')"
        :hint="t('editor.nameHint')"
        :placeholder="t('editor.developerPlaceholder')"
        :max="DDB_NAME_MAX"
        :invalid="isInvalid('developer')"
      />
    </div>

    <div class="mt-6 flex items-baseline justify-between gap-3">
      <h4 class="label-xs">{{ t('editor.times') }}</h4>
      <span class="text-[10px] uppercase tracking-[0.14em] text-ink-soft">{{ t('editor.timeHint') }}</span>
    </div>

    <div class="mt-2 divide-y divide-rule border-y border-ink">
      <div v-for="field in DDB_TIME_FIELDS" :key="field" class="py-2">
        <EditorTimeField
          :id="`${field}-${props.index}`"
          :model-value="recipe.times[field]"
          :label="t(`editor.${field}`)"
          :minutes-label="t('editor.minutes')"
          :seconds-label="t('editor.seconds')"
          :invalid="isInvalid(field)"
          @update:model-value="setTime(field, $event)"
        />
      </div>
    </div>
  </section>
</template>
