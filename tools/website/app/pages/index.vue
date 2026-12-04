<script setup lang="ts">
const { t } = useI18n()

useSeoMeta({
  title: () => t('meta.title'),
  description: () => t('meta.description'),
  ogTitle: () => t('meta.title'),
  ogDescription: () => t('meta.description'),
  ogType: 'website',
})
</script>

<template>
  <div class="flex min-h-screen flex-col">
    <AppNavbar />

    <main class="flex-1">
      <AppHero />
      <AppScreenshots />

      <ClientOnly>
        <DevEditor />

        <template #fallback>
          <section id="editor" class="border-t border-ink">
            <div class="mx-auto max-w-6xl px-4 py-16 sm:px-6">
              <p class="label-xs">{{ t('editor.loading') }}</p>
              <div class="mt-6 h-40 border border-rule" aria-hidden="true" />
            </div>
          </section>
        </template>
      </ClientOnly>
    </main>

    <AppFooter />
  </div>
</template>
