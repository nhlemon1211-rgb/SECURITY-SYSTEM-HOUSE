// Build trang artifact 1 file: node demo/build.mjs <bản copy skill stageshow đã npm install>
// Copy demo vào examples/esp32-cam của bản copy (index.tsx import ../../kit), bundle, ghi demo/esp32-security-cam.html.
import { cpSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { createRequire } from 'node:module'
import { dirname, join, resolve } from 'node:path'
import { fileURLToPath } from 'node:url'

const here = dirname(fileURLToPath(import.meta.url))
const skill = resolve(process.argv[2])
const dest = join(skill, 'examples/esp32-cam')
mkdirSync(dest, { recursive: true })
for (const f of ['index.tsx', 'page.tsx', 'cam.css', 'page.css', 'frame-person.jpg', 'frame-empty.jpg']) cpSync(join(here, f), join(dest, f))

const esbuild = createRequire(join(skill, 'package.json'))('esbuild')
const out = await esbuild.build({
  entryPoints: [join(dest, 'page.tsx')],
  bundle: true, minify: true, write: false, format: 'esm', target: 'es2022', jsx: 'automatic',
  loader: { '.jpg': 'dataurl' }, outdir: join(skill, '.out'), define: { 'process.env.NODE_ENV': '"production"' },
})
const js = out.outputFiles.find(f => f.path.endsWith('.js')).text.replaceAll('</script', '<\\/script')
const css = out.outputFiles.find(f => f.path.endsWith('.css')).text
writeFileSync(join(here, 'esp32-security-cam.html'),
  `<title>ESP32 Security Cam</title>\n<meta name="claude:viewport-fit-sides" content="cover">\n<style>\n${css}\n</style>\n<div id="root"></div>\n<script type="module">${js}</script>\n`)
console.log('built', readFileSync(join(here, 'esp32-security-cam.html')).length, 'bytes')
