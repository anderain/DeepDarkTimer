<script setup lang="ts">
// `seo: false` keeps the <html lang> attribute without emitting hreflang
// links, which would need a deployment URL via i18n.baseUrl.
const head = useLocaleHead({ seo: false })

useHead(() => ({
  htmlAttrs: head.value.htmlAttrs,
}))
</script>

<template>
  <div class="min-h-screen bg-paper text-ink">
    <NuxtPage />
  </div>
</template>
