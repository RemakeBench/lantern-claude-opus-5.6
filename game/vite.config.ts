import { defineConfig } from 'vite';
export default defineConfig({
  base: './', publicDir: 'public',
  server: { host: '127.0.0.1', watch: { ignored: ['**/work/**', '**/higgsfield/**', '**/bake/**', '**/pods/**', '**/screens/**'] } },
  preview: { host: '127.0.0.1' },
  build: { target: 'esnext', chunkSizeWarningLimit: 4000, assetsInlineLimit: 0 },
});
