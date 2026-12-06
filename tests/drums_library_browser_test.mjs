/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {chromium} from 'playwright';
import {createServer} from 'node:http';
import {readFileSync} from 'node:fs';
import {resolve,extname} from 'node:path';
const root=resolve('build/drums-preview/web-library');
const server=createServer((req,res)=>{try{const p=resolve(root,'.'+new URL(req.url,'http://localhost').pathname.replace(/\/$/,'/index.html'));if(!p.startsWith(root+'/'))throw Error('bad path');res.setHeader('Content-Type',({'.html':'text/html','.mjs':'text/javascript','.css':'text/css','.wasm':'application/wasm','.json':'application/json'})[extname(p)]||'application/octet-stream');res.end(readFileSync(p));}catch{res.statusCode=404;res.end();}});
await new Promise(r=>server.listen(0,'127.0.0.1',r));
let browser;
try{
 browser=await chromium.launch({channel:'chrome',headless:true,args:['--no-sandbox']});
 const page=await browser.newPage({viewport:{width:1440,height:1000}});const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.addInitScript(()=>{
  Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>{
   const {instance}=await WebAssembly.instantiate(await(await fetch('felucca.wasm')).arrayBuffer(),{}),e=instance.exports;e._initialize();e.web_nor_erase();e.web_boot();
   window.__testFM1=e;
   if(e.web_ud_library_recall(16)||e.web_ud_capture_track(0,0,0))throw Error('seed kit');
   e.web_ud_eq_test(0,9);e.web_ud_eq_test(1,-6);e.web_ud_eq_test(3,0);e.web_ud_fx_set_test(1,0,23);
   if(e.web_ud_capture_project(0,0))throw Error('seed section');
   let now=0;const input={id:'in',name:'FM1 mock',state:'connected',open:async()=>{}};
   const out={id:'out',name:'FM1 mock',state:'connected',open:async()=>{},send:a=>{const q=Uint8Array.from(a.slice(5,-1));new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),q.length).set(q);const n=e.web_ud_wire_call(q.length,++now,1);const d=new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();queueMicrotask(()=>input.onmidimessage?.({data:Uint8Array.from([240,125,70,76,110,...d,247])}));}};
   const access=new EventTarget();access.inputs=new Map([['in',input]]);access.outputs=new Map([['out',out]]);return access;
  }});
 });
 await page.goto('http://127.0.0.1:'+server.address().port+'/');
 await page.waitForFunction(()=>document.getElementById('status').textContent.startsWith('Ready.'));
 await page.click('[data-tab=samples]');assert.equal(await page.locator('#sample-rows tr').count(),16);
 assert.equal(await page.locator('#sample-write').isDisabled(),true);
 assert.deepEqual(await page.locator('#sample-rate option').evaluateAll(o=>o.map(x=>Number(x.value))),[8000,11025,16000,22050,32000]);
 // Exact final PCM size: a 100 ms, 16 kHz mono PCM WAV.
 const wav=Buffer.alloc(44+3200);wav.write('RIFF',0);wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);wav.writeUInt32LE(16000,24);wav.writeUInt32LE(32000,28);wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(3200,40);
 await page.selectOption('#sample-rate','16000');await page.locator('#sample-files').setInputFiles({name:'TEST HIT.wav',mimeType:'audio/wav',buffer:wav});
 await page.waitForFunction(()=>document.getElementById('sample-count').textContent==='1 / 16 slots');
 assert.match(await page.locator('#sample-used').textContent(),/1,600 B/);
 assert.equal(await page.locator('#sample-rows tr').first().locator('input').inputValue(),'TEST HIT');
 const sd=page.waitForEvent('download');await page.click('#sample-save');const sf=await sd;const sj=JSON.parse(readFileSync(await sf.path(),'utf8'));
 assert.equal(sj.slots.length,16);assert.equal(Buffer.from(sj.slots[0].pcm,'base64').length,1600);
 await page.locator('#sample-rows tr').first().getByRole('button',{name:'Clear',exact:true}).click();assert.equal(await page.locator('#sample-count').textContent(),'0 / 16 slots');
 await page.locator('#sample-collection').setInputFiles({name:'samples.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(sj))});
 await page.waitForFunction(()=>document.getElementById('sample-count').textContent==='1 / 16 slots');
 for(const [rate,size] of [[8000,800],[11025,1103]]){
  await page.selectOption('#sample-rate',String(rate));
  await page.locator('#sample-files').setInputFiles({name:'LOW RATE.wav',mimeType:'audio/wav',buffer:wav});
  await page.waitForFunction(()=>document.getElementById('sample-count').textContent==='2 / 16 slots');
  assert.equal((await page.locator('#sample-rows tr').nth(1).locator('td').nth(4).textContent()).replaceAll(',',''),size+' B');
  await page.locator('#sample-rows tr').nth(1).getByRole('button',{name:'Clear',exact:true}).click();
 }
 console.log('PASS: browser sample import, exact converted size, stable sixteen slots, export/import and blocked physical write');
 await page.click('[data-tab=user]');assert.equal(await page.locator('#tab-kits .dual-tables table').count(),2);assert.equal(await page.locator('#kit-rows tr').count(),8);assert.equal(await page.locator('#kit-rows-second tr').count(),8);await page.click('#add-factory');assert.equal(await page.locator('#kit-list .item').count(),16);
 const download=page.waitForEvent('download');await page.click('#kit-save');await page.getByRole('button',{name:'Save',exact:true}).click();const f=await download;assert.match(f.suggestedFilename(),/collection\.json$/);
 const path=await f.path();const chooser=page.waitForEvent('filechooser');await page.click('#kit-open');await (await chooser).setFiles({name:'collection.json',mimeType:'application/json',buffer:readFileSync(path)});await page.locator('#modal').getByRole('button',{name:'Open collection',exact:true}).click();await page.waitForFunction(()=>document.getElementById('kit-count').textContent==='16');
 await page.click('#connect');await page.waitForFunction(()=>document.getElementById('status').textContent.startsWith('Connected:'),{},{timeout:60000});
 await page.click('[data-tab=samples]');assert.match(await page.locator('#sample-capacity-note').textContent(),/228,864 B/);await page.click('[data-tab=user]');
 await page.locator('#kit-list .item').first().click();await page.locator('#tab-kits details').evaluate(e=>e.open=true);await page.selectOption('#kit-target','2');await page.click('#queue-kits');assert.match(await page.locator('#queue-count').textContent(),/1 changes/);
 await page.click('[data-tab=library]');await page.selectOption('#kit-target','19');await page.click('#queue-kits');assert.match(await page.locator('#queue-count').textContent(),/2 changes/);
 await page.click('#apply');await page.getByRole('button',{name:'Write to FM1',exact:true}).click();await page.waitForFunction(()=>document.getElementById('status').textContent.startsWith('All changes written'),{},{timeout:60000});
 assert.equal(await page.locator('#queue-count').textContent(),'0 changes queued');
 assert.match(await page.locator('#kit-rows tr[data-slot="19"] td:nth-child(2) input').inputValue(),/X ORIGINAL/);
 await page.click('[data-tab=user]');assert.match(await page.locator('#kit-rows tr[data-slot="2"] td:nth-child(2) input').inputValue(),/X ORIGINAL/);
 await page.click('[data-tab=backup]');const saved=page.waitForEvent('download');await page.click('#save-backup');await page.getByRole('button',{name:'Save',exact:true}).click();const backup=await saved;assert.match(backup.suggestedFilename(),/backup\.json$/);
 const backupPath=await backup.path();
 // Simulate an edit directly on the device, then refresh the browser's
 // snapshot and restore the downloaded file through the actual UI.
 await page.evaluate(()=>{const e=window.__testFM1;e.web_ud_eq_test(0,-12);e.web_ud_fx_set_test(1,0,61);if(e.web_ud_capture_project(0,0))throw Error('edit section');});
 await page.click('#refresh');await page.waitForFunction(()=>document.getElementById('status').textContent.startsWith('Device snapshot refreshed'),{},{timeout:60000});
 const restoreChooser=page.waitForEvent('filechooser');await page.click('#load-restore');await (await restoreChooser).setFiles({name:'backup.json',mimeType:'application/json',buffer:readFileSync(backupPath)});
 await page.waitForFunction(()=>document.getElementById('restore-info').textContent.includes('validated complete backup'));
 await page.click('#stage-restore');assert.match(await page.locator('#queue-count').textContent(),/2 changes/);
 await page.click('#apply');await page.getByRole('button',{name:'Write to FM1',exact:true}).click();await page.waitForFunction(()=>document.getElementById('status').textContent.startsWith('All changes written'),{},{timeout:60000});
 const values=await page.evaluate(()=>{const e=window.__testFM1;if(e.web_ud_project_recall(0,0))throw Error('recall restored section');return [e.web_ud_eq_test(0,-999),e.web_ud_eq_test(1,-999),e.web_ud_eq_test(3,-999),e.web_ud_fx_value(1,0)];});
 assert.deepEqual(values,[9,-6,0,23]);
 // Actual SAMPLES UI exercises the same real firmware dispatcher.
 await page.click('[data-tab=samples]');assert.equal(await page.locator('#sample-write').isEnabled(),true);
 await page.click('#sample-write');await page.getByRole('button',{name:'Write samples',exact:true}).click();
 await page.waitForFunction(()=>document.getElementById('sample-status').textContent.startsWith('Sample bank written and verified.'),{},{timeout:60000});
 assert.equal(await page.locator('#sample-write').isEnabled(),true);
 assert.match(await page.locator('#sample-capacity-note').textContent(),/Ready for sample transfers/);
 await page.click('#sample-read');await page.getByRole('button',{name:'Read samples',exact:true}).click();
 await page.waitForFunction(()=>document.getElementById('sample-status').textContent.startsWith('Read and verified sample bank.'),{},{timeout:60000});
 assert.equal(await page.locator('#sample-rows tr').first().locator('input').inputValue(),'TEST HIT');
 assert.match(await page.locator('#sample-used').textContent(),/1,600 B/);
 console.log('PASS: Web Library sample bank write, readback, no restart and device collection read');
 assert.equal(await page.locator('main').evaluate(e=>getComputedStyle(e).maxWidth),'1920px');assert.deepEqual(errors,[]);console.log('PASS: browser offline collection save/open, connect progress, staged USER/LIBRARY write, complete backup download and EQ/FX restoration');
}catch(error){console.error(error);for(const p of browser?.contexts().flatMap(c=>c.pages())||[])console.error('Browser state:',await p.locator('body').innerText());throw error;}finally{await browser?.close();await new Promise(r=>server.close(r));}
