/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync,existsSync} from 'node:fs';
const read=p=>readFileSync(p,'utf8');
const root='build/drums-preview/';
const readme=read('README.md'),svg=read('docs/mashina-overview.svg');
assert.match(readme,/^# MASHINA DRUMS/m);
assert.match(readme,/16 USER.*16 LIBRARY/);
assert.match(svg,/MASHINA DRUMS/);
for(const lang of ['en','es','ja','ru','sr','hi']){
 const f=lang==='en'?'docs/MASHINA_MANUAL.md':'docs/MASHINA_MANUAL.'+lang+'.md';
 const md=read(f);assert.match(md,/^# MASHINA DRUMS/m);
 for(const key of ['HUMANIZE','ALTERNATE','BANK MODE','LFO','16 USER','16 LIBRARY','DRUM-808','DRUM-909','DRUM-SMP','SAMPLES','PANIC MODE','## 7.','## 8.'])assert.ok(md.includes(key),lang+': '+key);
 assert.doesNotMatch(md,/96 LIBRARY positions|001–128|mashina-fm1-fw\//);
}
for(const f of ['index.html','manual/index.html','web-library/guide.html','emu/index.html']){
 const h=read(root+f);assert.match(h,/MASHINA DRUMS/);assert.doesNotMatch(h,/@PRODUCT_NAME@|@PRODUCT_REPO@|@DRUMS_BUILD@|<!--LOCALIZED_LIBRARY_GUIDE-->|<!--MASHINA_MANUAL_CONTENT-->/);
 if(!f.startsWith('emu/'))for(const l of ['en','es','ja','ru','sr','hi'])assert.match(h,new RegExp('data-manual-lang="'+l+'"'));
}
for(const f of ['mashina-overview.svg','emu/felucca.wasm','mashina-nav.js','web-library/index.html','web-library/drums-library-ui.mjs','web-library/drums-library-core.mjs','web-library/felucca.wasm'])assert.ok(existsSync(root+f));
console.log('PASS: DRUMS overview, six manuals, six-language home and library guide, branded emulator and preview assets');
