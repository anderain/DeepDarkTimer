<script setup lang="ts">
const props = defineProps<{
  canExport: boolean
  count: number
  bytes: number
}>()

const emit = defineEmits<{
  export: []
  import: [bytes: Uint8Array]
  reset: []
}>()

const { t } = useI18n()
const input = ref<HTMLInputElement | null>(null)

async function onChange(event: Event) {
  const target = event.target as HTMLInputElement
  const file = target.files?.[0]
  if (!file) return

  try {
    const buffer = await file.arrayBuffer()
    emit('import', new Uint8Array(buffer))
  } finally {
    target.value = ''
  }
}
</script>

<template>
  <div class="flex flex-wrap items-center gap-2 border-t border-ink p-4">
    <button type="button" class="btn btn-solid" :disabled="!props.canExport" @click="emit('export')">
      {{ t('editor.export') }}
    </button>

    <button type="button" class="btn" @click="input?.click()">
      {{ t('editor.import') }}
    </button>

    <input
      ref="input"
      type="file"
      accept=".ddb,application/octet-stream"
      class="sr-only"
      :aria-label="t('editor.import')"
      @change="onChange"
    />

    <span class="ml-auto text-[10px] tabular-nums text-ink-soft">
      {{ t('editor.size', { count: props.count, bytes: props.bytes }, props.count) }}
    </span>
  </div>
</template>
