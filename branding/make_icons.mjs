// Draws every Lithium logo and app icon from the shapes below and writes them
// to src/, from where tools/apply.py puts them over Chromium's own.
//
//   node branding/make_icons.mjs
//
// Needs Playwright with Chromium, which does the drawing.
import {mkdirSync, writeFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {dirname, join} from 'node:path';
import {fileURLToPath} from 'node:url';

const require = createRequire(import.meta.url);
const {chromium} = require('playwright');

const SRC = join(dirname(fileURLToPath(import.meta.url)), '..', 'src');
const THEME = 'chrome/app/theme';

// The letters "Li" on a 24 x 24 grid, as the corners of each shape.
const LETTERS = [
  [[6, 6], [9, 6], [9, 15], [13.5, 15], [13.5, 18], [6, 18]],  // L
  [[15.5, 9.75], [18.5, 9.75], [18.5, 18], [15.5, 18]],        // i
  [[15.5, 6], [18.5, 6], [18.5, 8.5], [15.5, 8.5]],            // its dot
];
const letters = (fill) => LETTERS
    .map((points) => `<polygon points="${points.join(' ')}" fill="${fill}"/>`)
    .join('');
// The same shapes as commands for a Chromium vector icon.
const letterCommands = LETTERS.flatMap(([[x, y], ...rest]) => [
  `MOVE_TO, ${x}, ${y},`,
  ...rest.map(([x, y]) => `LINE_TO, ${x}, ${y},`),
  'CLOSE,',
]);

const gradient = `<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1">
<stop offset="0" stop-color="#F0475D"/><stop offset="1" stop-color="#B3122F"/>
</linearGradient></defs>`;

// The logo as it is used inside the browser. It fills its whole box.
const logo = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">
${gradient}<rect width="24" height="24" rx="4" fill="url(#g)"/>
${letters('#fff')}</svg>`;

// The app icon follows Apple's grid: an 824 px tile on a 1024 px canvas.
const appIcon = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 1024">
${gradient}<defs><filter id="s" x="-20%" y="-20%" width="140%" height="140%">
<feDropShadow dx="0" dy="10" stdDeviation="10" flood-opacity=".3"/></filter></defs>
<rect x="100" y="100" width="824" height="824" rx="186" fill="url(#g)" filter="url(#s)"/>
<g transform="translate(148 148) scale(30.333)">${letters('#fff')}</g></svg>`;

const wordmark = (color) => `
<div style="display:flex;align-items:center;height:32px;gap:9px">
<svg width="28" height="28">${logo}</svg>
<span style="font:500 24px/32px 'Liberation Sans',Arial,sans-serif;color:${color}">Lithium</span></div>`;

const browser = await chromium.launch();

async function png(html, width, height, scale = 1) {
  const page = await browser.newPage(
      {viewport: {width, height}, deviceScaleFactor: scale});
  await page.setContent(
      `<style>*{margin:0}body{width:${width}px;height:${height}px;overflow:hidden}
      body>svg{display:block;width:${width}px;height:${height}px}</style>${html}`);
  const image = await page.screenshot({omitBackground: true});
  await page.close();
  return image;
}

function write(path, data) {
  const target = join(SRC, path);
  mkdirSync(dirname(target), {recursive: true});
  writeFileSync(target, data);
  console.log(path);
}

// Logos.
for (const size of [16, 24, 48, 64, 128, 256]) {
  write(`${THEME}/chromium/product_logo_${size}.png`, await png(logo, size, size));
}
for (const [folder, scale] of [['default_100_percent', 1], ['default_200_percent', 2]]) {
  for (const size of [16, 32]) {
    write(`${THEME}/${folder}/chromium/product_logo_${size}.png`,
          await png(logo, size, size, scale));
  }
  for (const [suffix, color] of [['', '#3c4043'], ['_white', '#fff']]) {
    write(`components/resources/${folder}/chromium/product_logo${suffix}.png`,
          await png(wordmark(color), 171, 32, scale));
    write(`${THEME}/${folder}/chromium/product_logo_name_22${suffix}.png`,
          await png(`<div style="transform:scale(.6875);transform-origin:0 0">${wordmark(color)}</div>`,
                    97, 22, scale));
  }
}
write(`${THEME}/chromium/product_logo.svg`, logo + '\n');
write(`${THEME}/chromium/product_logo_animation.svg`, logo + '\n');

// The Mac app icon: a list of PNG files, each with a type that gives its size.
const chunks = [];
for (const [type, size] of [
       ['ic11', 32], ['ic12', 64], ['ic07', 128], ['ic08', 256], ['ic13', 256],
       ['ic09', 512], ['ic14', 512], ['ic10', 1024],
     ]) {
  const image = await png(appIcon, size, size);
  const header = Buffer.alloc(8);
  header.write(type, 'latin1');
  header.writeUInt32BE(image.length + 8, 4);
  chunks.push(header, image);
}
const body = Buffer.concat(chunks);
const header = Buffer.alloc(8);
header.write('icns', 'latin1');
header.writeUInt32BE(body.length + 8, 4);
write(`${THEME}/chromium/mac/app.icns`, Buffer.concat([header, body]));

// The one-color icon in the address bar on Lithium's own pages.
const icon = ['CANVAS_DIMENSIONS, 24,', 'ROUND_RECT, 2, 2, 20, 20, 3,',
              ...letterCommands];
const notice = `// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

`;
write('components/vector_icons/chromium/product.icon',
      notice + icon.join('\n').replace(/,$/, '') + '\n');

const colored = ['CANVAS_DIMENSIONS, 24,',
                 'PATH_COLOR_ARGB, 0xFF, 0xD1, 0x2B, 0x45,',
                 'ROUND_RECT, 0, 0, 24, 24, 4,', 'NEW_PATH,',
                 'PATH_COLOR_ARGB, 0xFF, 0xFF, 0xFF, 0xFF,',
                 ...letterCommands];
write('components/vector_icons/chromium/product_refresh.icon',
      notice + colored.join('\n').replace(/,$/, '') + '\n');

if (process.argv[2]) {
  writeFileSync(process.argv[2], await png(
      `<div style="display:flex;gap:20px;padding:20px;align-items:center;background:#ddd">
       ${[256, 128, 64, 32].map((s) => `<svg width="${s}" height="${s}">${appIcon}</svg>`).join('')}
       ${[64, 32, 16].map((s) => `<svg width="${s}" height="${s}">${logo}</svg>`).join('')}
       ${wordmark('#3c4043')}</div>`, 1000, 300));
}
await browser.close();
