<script setup lang="ts">
const props = defineProps<{
  label: string
  id: string
  minutesLabel: string
  secondsLabel: string
  invalid?: boolean
}>()

const model = defineModel<string>({ required: true })

const minutes = ref(model.value.slice(0, 2))
const seconds = ref(model.value.slice(2, 4))

const minutesEl = ref<HTMLInputElement | null>(null)
const secondsEl = ref<HTMLInputElement | null>(null)

const pad = (value: string) => value.padStart(2, '0')

watch(model, (value) => {
  if (value === pad(minutes.value) + pad(seconds.value)) return
  minutes.value = value.slice(0, 2)
  seconds.value = value.slice(2, 4)
})

function push() {
  const next = pad(minutes.value).slice(0, 2) + pad(seconds.value).slice(0, 2)
  if (next !== model.value) model.value = next
}

function onInput(part: 'minutes' | 'seconds', event: Event) {
  const input = event.target as HTMLInputElement
  const digits = input.value.replace(/\D/g, '').slice(0, 2)
  if (input.value !== digits) input.value = digits

  if (part === 'minutes') {
    minutes.value = digits
    if (digits.length === 2) secondsEl.value?.focus()
  } else {
    seconds.value = digits
  }

  push()
}

function clamp(part: 'minutes' | 'seconds') {
  const raw = part === 'minutes' ? minutes.value : seconds.value
  const max = part === 'minutes' ? 99 : 59
  const value = Math.min(max, Math.max(0, Number(raw || '0')))
  const text = String(value).padStart(2, '0')

  if (part === 'minutes') minutes.value = text
  else seconds.value = text

  push()
}

function onKeydown(part: 'minutes' | 'seconds', event: KeyboardEvent) {
  if (event.key === 'ArrowUp' || event.key === 'ArrowDown') {
    event.preventDefault()
    const max = part === 'minutes' ? 99 : 59
    const current = Number((part === 'minutes' ? minutes.value : seconds.value) || '0')
    let next = current + (event.key === 'ArrowUp' ? 1 : -1)
    if (next > max) next = 0
    if (next < 0) next = max
    const text = String(next).padStart(2, '0')

    if (part === 'minutes') minutes.value = text
    else seconds.value = text

    push()
    return
  }

  if (event.key === 'Backspace' && part === 'seconds' && seconds.value === '') {
    minutesEl.value?.focus()
  }
}

const inputClass =
  'w-9 border border-ink bg-paper px-1 py-1 text-center text-sm tabular-nums focus:outline-none focus:ring-2 focus:ring-ink'
</script>

<template>
  <div class="flex items-center justify-between gap-3">
    <label :for="`${id}-minutes`" class="label-xs">{{ label }}</label>

    <div
      class="flex items-center gap-1 py-0.5"
      :class="props.invalid ? 'border border-dashed border-ink px-1' : ''"
    >
      <input
        :id="`${id}-minutes`"
        ref="minutesEl"
        :value="minutes"
        type="text"
        inputmode="numeric"
        maxlength="2"
        autocomplete="off"
        :class="inputClass"
        :aria-label="`${label} ${minutesLabel}`"
        :aria-invalid="props.invalid ? 'true' : undefined"
        @input="onInput('minutes', $event)"
        @blur="clamp('minutes')"
        @keydown="onKeydown('minutes', $event)"
      />
      <span aria-hidden="true" class="text-xs">:</span>
      <input
        :id="`${id}-seconds`"
        ref="secondsEl"
        :value="seconds"
        type="text"
        inputmode="numeric"
        maxlength="2"
        autocomplete="off"
        :class="inputClass"
        :aria-label="`${label} ${secondsLabel}`"
        :aria-invalid="props.invalid ? 'true' : undefined"
        @input="onInput('seconds', $event)"
        @blur="clamp('seconds')"
        @keydown="onKeydown('seconds', $event)"
      />
    </div>
  </div>
</template>
