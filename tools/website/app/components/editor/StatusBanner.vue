<script setup lang="ts">
defineProps<{
  tone: 'ok' | 'error'
  message: string
}>()

const emit = defineEmits<{ dismiss: [] }>()

const { t } = useI18n()
</script>

<template>
  <div
    class="flex items-start gap-3 border border-ink px-4 py-3 text-[11px]"
    :class="tone === 'error' ? 'border-dashed' : ''"
    role="status"
  >
    <span
      class="mt-0.5 h-3 w-3 shrink-0 border border-ink"
      :class="tone === 'ok' ? 'bg-ink' : 'checker text-ink'"
      aria-hidden="true"
    />

    <p class="flex-1 leading-relaxed">{{ message }}</p>

    <button
      type="button"
      class="shrink-0 text-[10px] uppercase tracking-[0.14em] underline underline-offset-2"
      @click="emit('dismiss')"
    >
      {{ t('editor.dismiss') }}
    </button>
  </div>
</template>
