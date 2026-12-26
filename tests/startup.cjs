// Exercise the Pages project path and its same-origin, self-contained fallback.
const { chromium } = require('playwright-core');
const assert = require('node:assert/strict');
const path = require('node:path');
const root = path.resolve(__dirname, '..');
const url = 'https://gbgame.test/All-Rounder-GB/';
const save = '2 1 5 1 1 0 0 33 4 284 354 0';

(async () => {
  const browser = await chromium.launch({ executablePath: process.env.CHROME,
    args: ['--enable-unsafe-swiftshader', '--use-angle=swiftshader'] });
  try {
    for (const fault of ['missing-script', 'blocked-wasm', 'truncated', 'stalled', 'no-webgl']) {
      const page = await browser.newPage();
      try {
        await page.addInitScript(({ fault, save }) => {
          if (location.pathname.endsWith('/')) localStorage.setItem('gb.apricot.v2', save);
          if (fault === 'no-webgl') {
            const get = HTMLCanvasElement.prototype.getContext;
            HTMLCanvasElement.prototype.getContext = function (type, ...args) {
              return type.startsWith('webgl') ? null : get.call(this, type, ...args);
            };
          }
          if (fault === 'stalled') {
            // Leave a real stream open after the first chunk and speed up the idle timer.
            const original = window.setTimeout;
            window.setTimeout = (fn, ms, ...args) => original(fn, ms === 20000 ? 1500 : ms, ...args);
            window.fetch = () => Promise.resolve(new Response(new ReadableStream({
              start(controller) { controller.enqueue(new Uint8Array(1000000)); }
            })));
          }
        }, { fault, save });
        await page.route('**/*', r => {
          const req = r.request().url();
          if (!req.startsWith(url)) return r.abort();
          const file = req.slice(url.length).split('?')[0] || 'index.html';
          if (file === 'play.html') return r.fulfill({path:path.join(root, 'All-Rounder GB.html')});
          if (file === 'index.js' && fault === 'missing-script') return r.abort();
          if (file === 'index.wasm' && fault === 'blocked-wasm') return r.fulfill({status:403});
          if (file === 'index.wasm' && fault === 'truncated') return r.fulfill({body:Buffer.alloc(32)});
          return r.fulfill({path:path.join(root, 'dist', file)});
        });
        await page.goto(url, {waitUntil:'commit'});
        if (fault === 'no-webgl') {
          await page.getByText(/WebGL 2 is unavailable/).waitFor({timeout:8000});
          assert.equal(await page.locator('body.ready').count(), 0);
        } else {
          if (fault === 'stalled') await page.getByText(/Downloading game · [1-9]\d?%/).waitFor({timeout:4000});
          await page.waitForURL(url+'play.html', {timeout:8000});
          await page.waitForSelector('body.ready', {timeout:10000});
          await page.keyboard.press('Enter');
          await page.waitForFunction(() => Module.onTitle === false || Module.onTitle === 0, null, {timeout:5000});
          assert.equal(await page.evaluate(() => localStorage.getItem('gb.apricot.v2')), save);
        }
        console.log(fault, 'passed');
      } finally { await page.close(); }
    }
  } finally { await browser.close(); }
})().catch(e => { console.error(e); process.exit(1); });
