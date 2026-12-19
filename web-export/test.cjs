const { chromium } = require(process.env.PLAYWRIGHT_ROOT);
const { once } = require('node:events');
const { spawn } = require('node:child_process');
const { mkdir } = require('node:fs/promises');
const { resolve } = require('node:path');

(async () => {
  const output = resolve('build/web');
  const preview = resolve('build/browser-preview');
  await mkdir(preview, { recursive: true });
  const server = spawn(process.execPath, [resolve(output, 'serve-web.mjs')], {
    stdio: ['ignore', 'pipe', 'inherit'],
  });
  let browser;
  try {
    await Promise.race([
      once(server.stdout, 'data'),
      once(server, 'exit').then(([code]) => { throw new Error('Server exited: ' + code); }),
    ]);
    browser = await chromium.launch({ headless: true, args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
    async function openGame(route) {
      const page = await browser.newPage({ viewport: { width: 1344, height: 756 } });
      const errors = [];
      page.on('pageerror', error => errors.push(error.message));
      page.on('console', message => {
        const line = message.text();
        if (/ERROR:|SCRIPT ERROR:|midnight:|Godot smoke FAIL/.test(line)) errors.push(line);
        if (/Godot smoke/.test(line)) console.log(line);
      });
      if (route !== undefined) {
        await page.route('**/midnight.wasm', request =>
          request.fulfill({ path: resolve('build/test-wasm', route + '.wasm'), contentType: 'application/wasm' }));
      }
      return { page, errors };
    }
    for (let route = 0; route < 4; route++) {
      const { page, errors } = await openGame(route);
      const smoke = page.waitForEvent('console', {
        predicate: msg => /Godot smoke (PASS|FAIL)/.test(msg.text()),
        timeout: 65000,
      });
      await page.goto('http://127.0.0.1:8060/');
      const message = (await smoke).text();
      if (!message.includes('PASS') || !message.includes('(route ' + route + ')') || errors.length)
        throw new Error('Browser route ' + route + ': ' + [message, ...errors].join('\n'));
      await page.close();
    }

    const { page, errors } = await openGame();
    await page.goto('http://127.0.0.1:8060/');
    const canvas = page.locator('canvas');
    await canvas.focus();
    await page.waitForTimeout(2500);
    const title = await canvas.screenshot({ path: resolve(preview, 'title.png') });
    const bounds = await canvas.boundingBox();
    if (!bounds) throw new Error('Canvas not available');
    const click = (x, y) => page.mouse.click(bounds.x + x * bounds.width / 1344, bounds.y + y * bounds.height / 756);
    await click(660, 416);
    await page.waitForTimeout(1300);
    await click(1200, 689);
    await page.waitForTimeout(3500);
    const desk = await canvas.screenshot({ path: resolve(preview, 'counter.png') });
    if (title.equals(desk) || errors.length) throw new Error('Release did not reach counter: ' + errors.join('\n'));
    console.log('Release: title, start button, skip opening and counter rendered.');
  } finally {
    await browser?.close();
    server.kill();
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
