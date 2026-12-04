<script setup lang="ts">
import { sanitizeAscii } from '~/utils/ddb'

const props = defineProps<{
  id: string
  label: string
  hint: string
  placeholder: string
  max: number
  invalid?: boolean
}>()

const model = defineModel<string>({ required: true })

function onInput(event: Event) {
  const input = event.target as HTMLInputElement
  const clean = sanitizeAscii(input.value, props.max)
  if (input.value !== clean) input.value = clean
  model.value = clean
}
</script>

<template>
  <div>
    <div class="flex items-baseline justify-between gap-2">
      <label :for="id" class="label-xs">{{ label }}</label>
      <span class="text-[10px] tabular-nums text-ink-soft">{{ model.length }}/{{ max }}</span>
    </div>

    <input
      :id="id"
      :value="model"
      :placeholder="placeholder"
      :maxlength="max"
      type="text"
      autocomplete="off"
      autocapitalize="off"
      spellcheck="false"
      class="field mt-1"
      :class="{ 'field-invalid': invalid }"
      :aria-invalid="invalid ? 'true' : undefined"
      @input="onInput"
    />

    <p class="mt-1 text-[10px] text-ink-soft">{{ hint }}</p>
  </div>
</template>
