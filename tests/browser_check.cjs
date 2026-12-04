// Real Chromium smoke test; public CI uses synthetic disks only.
// Optional private corpus: PINKIE_WEB_ADFS='["disk1.adf","disk2.adf","disk3.adf"]'.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const http = require('node:http');
const path = require('node:path');
const { chromium } = require('playwright');

(async () => {
  const artifact = path.resolve(process.argv[2]);
  const errors = [];
  const server = http.createServer((req, res) => {
    if (req.url === '/favicon.ico') { res.writeHead(204).end(); return; }
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
    fs.createReadStream(artifact).pipe(res);
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  const browser = await chromium.launch({
    executablePath: process.env.BROWSER_EXECUTABLE || undefined,
    headless: true, args: ['--no-sandbox', '--enable-unsafe-swiftshader'],
  });
  try {
    const context = await browser.newContext({ deviceScaleFactor: 1.9 });
    const page = await context.newPage();
    page.on('pageerror', error => errors.push(error.message));
    page.on('request', request => {
      assert.equal(request.method(), 'GET', 'Game disks must never be uploaded');
      assert.ok(request.url().startsWith('http://127.0.0.1:') || request.url().startsWith('data:') || request.url().startsWith('blob:http://127.0.0.1:'), 'Single file must work offline');
    });
    const url = `http://127.0.0.1:${server.address().port}/`;
    await page.goto(url);
    await page.waitForFunction(() => !document.querySelector('#disks').disabled, null, { timeout: 60000 });
    // SDL can write rounded inline sizes on fractional-DPI displays. Layout
    // must keep its own stable size instead of feeding those values back.
    await page.evaluate(() => {const c=Module.canvas;c.hidden=false;c.style.width='1px';c.style.height='1px';});
    const bounds=await page.locator('#canvas').boundingBox();
    assert.ok(bounds.width>300 && bounds.height>200, 'Canvas must resist fractional-DPI size feedback');
    await page.evaluate(() => {Module.canvas.hidden=true;Module.canvas.style.removeProperty('width');Module.canvas.style.removeProperty('height');});
    assert.equal(await page.locator('#play').isDisabled(), true);
    await page.locator('#disks').setInputFiles([0, 1, 2].map(i => ({
      name: `invalid-${i}.adf`, mimeType: 'application/octet-stream', buffer: Buffer.alloc(901120),
    })));
    await page.locator('#import').click();
    await page.waitForFunction(() => document.querySelector('#status').textContent.startsWith('Import failed:'));
    assert.equal(await page.locator('#play').isDisabled(), true);
    assert.equal(await page.evaluate(() => Module.FS.readdir('/incoming').length), 2, 'Temporary disks removed after failed import');
    await page.evaluate(async () => {
      Module.FS.mkdirTree('/persist/config/pinkie-port');
      Module.FS.writeFile('/persist/config/pinkie-port/settings.ini', 'master_volume=37\n');
      await Module.pinkieSave();
    });
    await page.reload();
    await page.waitForFunction(() => !document.querySelector('#disks').disabled);
    assert.equal(await page.evaluate(() => Module.FS.readFile('/persist/config/pinkie-port/settings.ini', { encoding: 'utf8' })), 'master_volume=37\n');
    console.log('PASS: single-file boot, invalid disk rejection, temporary disk cleanup, IndexedDB reload');
    // Independently encoded, data-free v1 progress fixture (native CLI uses the same format).
    const saveHeader=Buffer.from([80,75,83,86,0,1,5,...Buffer.from('S1L01')]);
    const values=Buffer.alloc(10);values.writeUInt32BE(12345);values[4]=2;values[5]=145;values.writeUInt16BE(777,6);values[8]=42;values[9]=1;
    const unlocked=Buffer.alloc(100);unlocked[0]=1;
    const mapFields=Buffer.from([0,0,0,0,1,0,0,0,8,62,242,0]);
    const payload=Buffer.concat([saveHeader,values,unlocked,Buffer.alloc(100),Buffer.alloc(100,7),mapFields]);
    let sum=2166136261;for(const byte of payload)sum=Math.imul(sum^byte,16777619)>>>0;
    const footer=Buffer.alloc(4);footer.writeUInt32BE(sum);
    const saveFixture=Buffer.concat([payload,footer]);
    await page.locator('#import-progress').setInputFiles({name:'portable.pinkiesave',mimeType:'application/octet-stream',buffer:saveFixture});
    await page.waitForFunction(()=>document.querySelector('#status').textContent.startsWith('Save imported.'));
    const downloadPromise=page.waitForEvent('download');await page.locator('#export-progress').click();
    const download=await downloadPromise;assert.deepEqual(fs.readFileSync(await download.path()),saveFixture);
    await page.locator('#import-progress').setInputFiles({name:'damaged.pinkiesave',mimeType:'application/octet-stream',buffer:Buffer.from('damaged')});
    await page.waitForFunction(()=>document.querySelector('#status').textContent.startsWith('Save import failed:'));
    assert.deepEqual(Buffer.from(await page.evaluate(()=>Array.from(Module.FS.readFile('/persist/data/pinkie/progress.pinkiesave')))),saveFixture);
    await page.reload();await page.waitForFunction(()=>!document.querySelector('#disks').disabled);
    assert.equal(await page.locator('#export-progress').isDisabled(),false);
    await page.locator('#save-slot').selectOption('1');
    await page.waitForFunction(()=>!document.querySelector('#save-slot').disabled);
    assert.equal(await page.locator('#export-progress').isDisabled(),true);
    await page.locator('#import-progress').setInputFiles({name:'slot2.pinkiesave',mimeType:'application/octet-stream',buffer:saveFixture});
    await page.waitForFunction(()=>!document.querySelector('#export-progress').disabled);
    await page.reload();await page.waitForFunction(()=>!document.querySelector('#save-slot').disabled);
    assert.equal(await page.locator('#save-slot').inputValue(),'1');
    assert.deepEqual(Buffer.from(await page.evaluate(()=>Array.from(Module.FS.readFile('/persist/data/pinkie/progress-2.pinkiesave')))),saveFixture);
    await page.locator('#save-slot').selectOption('0');
    await page.waitForFunction(()=>!document.querySelector('#save-slot').disabled);
    assert.deepEqual(Buffer.from(await page.evaluate(()=>Array.from(Module.FS.readFile('/persist/data/pinkie/progress.pinkiesave')))),saveFixture);
    console.log('PASS: independent adventure slots, selection persistence and portable save exchange');


    if (process.env.PINKIE_WEB_ADFS) {
      await page.addInitScript(() => {
        const original = AudioContext.prototype.createScriptProcessor;
        window.pinkieAudioPeak = 0;
        AudioContext.prototype.createScriptProcessor = function (...args) {
          const node = original.apply(this, args);
          Object.defineProperty(node, 'onaudioprocess', { set(callback) {
            node.addEventListener('audioprocess', event => {
              callback.call(node, event);
              const samples = event.outputBuffer.getChannelData(0);
              for (const sample of samples) window.pinkieAudioPeak = Math.max(window.pinkieAudioPeak, Math.abs(sample));
            });
          } });
          return node;
        };
      });
      const disks = JSON.parse(process.env.PINKIE_WEB_ADFS);
      assert.equal(disks.length, 3);
      await page.locator('#disks').setInputFiles(disks);
      await page.locator('#import').click();
      await page.waitForFunction(() => /^(Import complete|Import failed|Could not save)/.test(document.querySelector('#status').textContent), null, { timeout: 60000 });
      assert.match(await page.locator('#status').textContent(), /^Import complete/);
      assert.equal(await page.evaluate(() => Module.FS.readdir('/incoming').length), 2);
      await page.reload();
      await page.waitForFunction(() => !document.querySelector('#play').disabled);
      assert.match(await page.locator('#status').textContent(), /Saved game data found/);
      await page.locator('#play').click();
      await page.waitForTimeout(2500);
      assert.equal(await page.locator('#canvas').isVisible(), true);
      // Rendering changes the originally transparent drawing buffer.
      assert.equal(await page.evaluate(() => {
        const canvas = document.querySelector('#canvas');
        return canvas.width > 0 && canvas.height > 0 && !document.querySelector('#status').textContent.includes('failed');
      }), true);
      await page.waitForFunction(() => window.pinkieAudioPeak > 0.001);
      await page.keyboard.press('F1');
      await page.waitForTimeout(300);
      await page.screenshot({ path: path.join(path.dirname(artifact), 'browser-options.png') });
      console.log('PASS: private ADF import, saved import reload, interactive start, non-silent audio and options key');
    }
    assert.deepEqual(errors, []);
    // Also boot the release directly from disk, without a web server.
    const local = await context.newPage();
    local.on('pageerror', error => errors.push(error.message));
    await local.goto('file://' + artifact);
    await local.waitForFunction(() => !document.querySelector('#disks').disabled);
    assert.deepEqual(errors, []);
    console.log('PASS: direct file:// startup');
    const unavailable = await context.newPage();
    unavailable.on('pageerror', error => errors.push(error.message));
    await unavailable.addInitScript(() => Object.defineProperty(window, 'indexedDB', { get() { throw new Error('Storage denied'); } }));
    await unavailable.goto(url);
    await unavailable.waitForFunction(() => !document.querySelector('#disks').disabled);
    assert.match(await unavailable.locator('#status').textContent(), /storage is unavailable/);
    assert.deepEqual(errors, []);
    console.log('PASS: denied browser storage leaves session import available');
  } finally {
    await browser.close();
    await new Promise(resolve => server.close(resolve));
  }
})().catch(error => { console.error(error); process.exitCode = 1; });
