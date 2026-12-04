<script setup lang="ts">
import launcherEn from '~/assets/images/0-launcher-en.png'
import launcherZh from '~/assets/images/0-launcher-zh.png'
import timerEn from '~/assets/images/1-timer-screen-en.png'
import timerZh from '~/assets/images/1-timer-screen-zh.png'
import recipeFilmEn from '~/assets/images/2-recipe-film-en.png'
import recipeFilmZh from '~/assets/images/2-recipe-film-zh.png'
import recipeDevEn from '~/assets/images/3-recipe-dev-en.png'
import recipeDevZh from '~/assets/images/3-recipe-dev-zh.png'

const { t, locale } = useI18n()

const shots = computed(() => {
  const zh = locale.value === 'zh'

  return [
    { src: zh ? launcherZh : launcherEn, key: 'screens.launcher' },
    { src: zh ? timerZh : timerEn, key: 'screens.timer' },
    { src: zh ? recipeFilmZh : recipeFilmEn, key: 'screens.recipeFilm' },
    { src: zh ? recipeDevZh : recipeDevEn, key: 'screens.recipeTime' },
  ]
})
</script>

<template>
  <section id="screens" class="border-t border-ink">
    <div class="mx-auto max-w-6xl px-4 py-12 sm:px-6 sm:py-16">
      <p class="label-xs">{{ t('screens.label') }}</p>
      <h2 class="mt-2 text-2xl font-bold tracking-tight sm:text-3xl">
        {{ t('screens.title') }}
      </h2>

      <div class="mt-8 grid gap-5 sm:grid-cols-2">
        <figure
          v-for="shot in shots"
          :key="shot.key"
          class="border border-ink bg-paper"
        >
          <img
            :src="shot.src"
            :alt="t(shot.key)"
            class="block w-full bg-white"
            loading="lazy"
          />
          <figcaption class="border-t border-ink px-3 py-2 text-[11px] uppercase tracking-[0.16em] text-ink-soft">
            {{ t(shot.key) }}
          </figcaption>
        </figure>
      </div>
    </div>
  </section>
</template>
