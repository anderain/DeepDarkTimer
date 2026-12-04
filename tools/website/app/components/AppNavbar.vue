<script setup lang="ts">
const { t, locale } = useI18n()
const localePath = useLocalePath()
const switchLocalePath = useSwitchLocalePath()
const colorMode = useColorMode()

const languages = [
  { code: 'en', label: 'EN' },
  { code: 'zh', label: '中文' },
] as const

const sections = [
  { hash: '#overview', key: 'nav.overview' },
  { hash: '#editor', key: 'nav.editor' },
] as const

function toggleTheme() {
  colorMode.preference = colorMode.value === 'dark' ? 'light' : 'dark'
}
</script>

<template>
  <header class="sticky top-0 z-30 border-b border-ink bg-paper">
    <div class="mx-auto flex max-w-6xl items-center gap-4 px-4 py-3 sm:px-6">
      <NuxtLink :to="localePath('/')" class="flex shrink-0 items-center gap-3">
        <img src="/logo.svg" alt="" class="h-5 w-5" aria-hidden="true" />
        <span class="text-xs font-bold uppercase tracking-[0.18em] sm:text-sm">DeepDarkTimer</span>
      </NuxtLink>

      <nav class="ml-auto hidden items-center gap-6 sm:flex">
        <NuxtLink
          v-for="section in sections"
          :key="section.hash"
          :to="{ path: localePath('/'), hash: section.hash }"
          class="label-xs hover:text-ink"
        >
          {{ t(section.key) }}
        </NuxtLink>
      </nav>

      <div class="ml-auto flex items-center gap-2 sm:ml-0">
        <div class="flex border border-ink">
          <NuxtLink
            v-for="(language, index) in languages"
            :key="language.code"
            :to="switchLocalePath(language.code)"
            :aria-current="locale === language.code ? 'true' : undefined"
            class="px-2 py-1 text-[10px] uppercase tracking-[0.12em] hover:bg-ink hover:text-paper"
            :class="[
              locale === language.code ? 'bg-ink text-paper' : '',
              index > 0 ? 'border-l border-ink' : '',
            ]"
          >
            {{ language.label }}
          </NuxtLink>
        </div>

        <button
          type="button"
          class="btn px-2 py-1"
          :aria-label="t('nav.theme')"
          :title="t('nav.theme')"
          @click="toggleTheme"
        >
          <span class="dark:hidden" aria-hidden="true">☀</span>
          <span class="hidden dark:inline" aria-hidden="true">☾</span>
        </button>
      </div>
    </div>
  </header>
</template>
