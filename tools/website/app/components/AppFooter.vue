<script setup lang="ts">
const { t } = useI18n()
</script>

<template>
  <footer class="border-t border-ink">
    <div class="mx-auto grid max-w-6xl gap-6 px-4 py-10 sm:grid-cols-2 sm:items-end sm:px-6">
      <div>
        <p class="flex items-center gap-2 text-xs font-bold uppercase tracking-[0.18em]">
          <img src="/logo.svg" alt="" class="h-4 w-4" aria-hidden="true" />
          DeepDarkTimer
        </p>
        <p class="mt-2 max-w-xs text-[11px] leading-relaxed text-ink-soft">
          {{ t('footer.tagline') }}
        </p>
      </div>

      <p class="text-[11px] leading-relaxed text-ink-soft">
        {{ t('footer.local') }}
      </p>
    </div>

    <div class="border-t border-ink px-4 py-3 text-center text-[10px] tracking-[0.18em] text-ink-soft">
      {{ t('footer.copyright') }}
    </div>
  </footer>
</template>
