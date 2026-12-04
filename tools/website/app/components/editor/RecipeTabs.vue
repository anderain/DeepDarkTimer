<script setup lang="ts">
import type { DdbRecipe } from '~/utils/ddb'

const props = defineProps<{
  recipes: DdbRecipe[]
  activeIndex: number
  max: number
  canAdd: boolean
}>()

const emit = defineEmits<{
  select: [index: number]
  add: []
  duplicate: [index: number]
  remove: [index: number]
  reset: []
}>()

const { t } = useI18n()

const pendingDelete = ref<number | null>(null)
const confirmingReset = ref(false)

function askDelete(index: number) {
  pendingDelete.value = index
  confirmingReset.value = false
}

function confirmDelete() {
  if (pendingDelete.value === null) return
  emit('remove', pendingDelete.value)
  pendingDelete.value = null
}

function confirmReset() {
  emit('reset')
  confirmingReset.value = false
}
</script>

<template>
  <aside class="border border-ink">
    <div class="flex items-center justify-between border-b border-ink px-3 py-2">
      <span class="label-xs">{{ t('editor.recipes') }}</span>
      <span class="text-[10px] tabular-nums text-ink-soft">{{ props.recipes.length }}/{{ props.max }}</span>
    </div>

    <ol class="max-h-[420px] divide-y divide-rule overflow-y-auto">
      <li v-for="(recipe, index) in props.recipes" :key="index">
        <div class="flex items-stretch">
          <button
            type="button"
            class="flex min-w-0 flex-1 items-center gap-2 px-3 py-2 text-left text-xs"
            :class="index === props.activeIndex ? 'bg-ink text-paper' : 'hover:bg-paper-soft'"
            :aria-current="index === props.activeIndex ? 'true' : undefined"
            @click="emit('select', index)"
          >
            <span class="shrink-0 tabular-nums opacity-60">{{ String(index + 1).padStart(2, '0') }}</span>
            <span class="truncate">{{ recipe.film || t('editor.untitled') }}</span>
          </button>

          <button
            type="button"
            class="border-l border-rule px-2 text-ink-soft hover:bg-ink hover:text-paper"
            :aria-label="`${t('editor.duplicate')} ${index + 1}`"
            @click="emit('duplicate', index)"
          >
            <svg viewBox="0 0 16 16" width="13" height="13" fill="none" stroke="currentColor" stroke-width="1.2" aria-hidden="true">
              <rect x="5.5" y="5.5" width="8" height="8" />
              <path d="M10.5 5.5v-3h-8v8h3" />
            </svg>
          </button>

          <button
            type="button"
            class="border-l border-rule px-2 text-ink-soft hover:bg-ink hover:text-paper"
            :aria-label="`${t('editor.remove')} ${index + 1}`"
            @click="askDelete(index)"
          >
            <svg viewBox="0 0 16 16" width="13" height="13" fill="none" stroke="currentColor" stroke-width="1.2" aria-hidden="true">
              <path d="M3.5 4.5h9" />
              <path d="M6.5 4.5V3h3v1.5" />
              <path d="M5 4.5l.6 8h4.8l.6-8" />
            </svg>
          </button>
        </div>
      </li>
    </ol>

    <div class="border-t border-ink p-2">
      <button type="button" class="btn w-full py-1.5" :disabled="!props.canAdd" @click="emit('add')">
        {{ props.canAdd ? t('editor.newRecipe') : t('editor.limitReached') }}
      </button>
    </div>

    <div v-if="pendingDelete !== null" class="border-t border-ink p-2 text-[11px]">
      <p class="mb-2">{{ t('editor.deleteConfirm', { n: pendingDelete + 1 }) }}</p>
      <div class="flex gap-2">
        <button type="button" class="btn flex-1 py-1" @click="confirmDelete">{{ t('editor.yes') }}</button>
        <button type="button" class="btn flex-1 py-1" @click="pendingDelete = null">{{ t('editor.no') }}</button>
      </div>
    </div>

    <div v-if="confirmingReset" class="border-t border-ink p-2 text-[11px]">
      <p class="mb-2">{{ t('editor.resetConfirm') }}</p>
      <div class="flex gap-2">
        <button type="button" class="btn flex-1 py-1" @click="confirmReset">{{ t('editor.yes') }}</button>
        <button type="button" class="btn flex-1 py-1" @click="confirmingReset = false">{{ t('editor.no') }}</button>
      </div>
    </div>

    <div class="flex items-center justify-between gap-2 border-t border-ink px-3 py-2">
      <span class="text-[10px] text-ink-soft">{{ t('editor.saved') }}</span>
      <button
        type="button"
        class="text-[10px] uppercase tracking-[0.14em] underline underline-offset-2 hover:text-ink"
        @click="confirmingReset = true; pendingDelete = null"
      >
        {{ t('editor.reset') }}
      </button>
    </div>
  </aside>
</template>
