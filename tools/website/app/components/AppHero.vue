<script setup lang="ts">
import heroImage from '~/assets/images/hero-image.webp'

const { t } = useI18n()
const localePath = useLocalePath()
</script>

<template>
  <section id="overview" class="border-b border-ink">
    <div class="mx-auto grid max-w-6xl items-center gap-10 px-4 py-14 sm:px-6 lg:grid-cols-[1.05fr_0.95fr] lg:py-20">
      <div>
        <h1 class="text-balance text-3xl font-bold leading-[1.1] tracking-tight sm:text-5xl">
          {{ t('hero.title') }}
        </h1>

        <p class="mt-5 max-w-xl text-sm leading-relaxed text-ink-soft">
          {{ t('hero.subtitle') }}
        </p>

        <div class="mt-8 flex flex-wrap gap-3">
          <button type="button" class="btn" disabled>
            {{ t('hero.ctaFirmware') }}
          </button>
          <button type="button" class="btn" disabled>
            {{ t('hero.ctaGithub') }}
          </button>
          <NuxtLink :to="{ path: localePath('/'), hash: '#editor' }" class="btn btn-solid">
            {{ t('hero.ctaEditor') }}
          </NuxtLink>
        </div>
      </div>

      <div>
        <img
          :src="heroImage"
          :alt="t('hero.imageAlt')"
          class="mx-auto w-full max-w-[360px]"
        />
      </div>
    </div>
  </section>
</template>
