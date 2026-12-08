/* SPDX-License-Identifier: GPL-3.0-only
 * Mobile Chromium touch/viewport and real firmware WASM protocol.
 * Not a physical Android USB-host test.
 */
import assert from 'node:assert/strict';
import {chromium} from 'playwright';
import {createServer} from 'node:http';
import {readFileSync,mkdirSync} from 'node:fs';
import {resolve,extname} from 'node:path';
const root=resolve('build/starter-web-library');
const server=createServer((req,res)=>{
 try{const p=resolve(root,'.'+new URL(req.url,'http://localhost').pathname.replace(/\/$/,'/index.html'));
 if(!p.startsWith(root+'/'))throw Error('bad path');
 res.setHeader('Content-Type',({'.html':'text/html','.mjs':'text/javascript','.css':'text/css','.wasm':'application/wasm','.json':'application/json'})[extname(p)]||'application/octet-stream');res.end(readFileSync(p));}
 catch{res.statusCode=404;res.end();}
});
await new Promise(r=>server.listen(0,'127.0.0.1',r));
const browser=await chromium.launch({headless:true,args:['--no-sandbox']});
try{
 const page=await browser.newPage({viewport:{width:360,height:800},deviceScaleFactor:2,isMobile:true,hasTouch:true,acceptDownloads:true,userAgent:'Mozilla/5.0 (Linux; Android 16) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/140.0.0.0 Mobile Safari/537.36'});
 page.setDefaultTimeout(30000);const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.addInitScript(()=>{
  window.__wake={acquired:0,released:0};
  Object.defineProperty(navigator,'wakeLock',{value:{request:async()=>{
   window.__wake.acquired++;const s=new EventTarget();s.release=async()=>{window.__wake.released++;s.dispatchEvent(new Event('release'));};return s;
  }}});
  Object.defineProperty(navigator,'requestMIDIAccess',{value:async opts=>{
   if(!opts.sysex)throw Error('Missing SysEx permission');
   const {instance}=await WebAssembly.instantiate(await(await fetch('felucca.wasm')).arrayBuffer(),{}),e=instance.exports;
   e._initialize();e.web_nor_erase();
   const starter=new Uint8Array(await(await fetch('starter-samples.bin')).arrayBuffer());
   if(starter[0]!==83||starter[1]!==77||starter[2]!==80||starter[3]!==51)throw Error('Missing starter bank fixture');
   new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(starter,0x71000);
   e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
   if(e.web_ud_library_read(0)!==0)throw Error('Missing starter kit');
   if(e.web_sq_seed_long()!==0)throw Error('Seed songs/patterns failed');
   const snapshot=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
   const second=await WebAssembly.instantiate(await(await fetch('felucca.wasm')).arrayBuffer(),{}),f=second.instance.exports;
   f._initialize();f.web_nor_erase();new Uint8Array(f.memory.buffer,f.web_nor(),f.web_nor_size()).set(snapshot);f.web_boot();for(let i=0;i<200;i++)f.web_render(1024);f.web_sq_test_init();
   window.__fm1=f;const input={id:'in',name:'FM1 USB MIDI',state:'connected',open:async()=>{}};
   const out={id:'out',name:'FM1 USB MIDI',state:'connected',open:async()=>{},send:a=>{
    const q=Uint8Array.from(a.slice(5,-1));new Uint8Array(f.memory.buffer,f.web_ud_wire_in(),q.length).set(q);
    const n=f.web_ud_wire_call(q.length,f.web_now_ms(),1);
    const d=new Uint8Array(f.memory.buffer,f.web_ud_wire_out(),n).slice();f.web_render(128);
    queueMicrotask(()=>input.onmidimessage?.({data:Uint8Array.from([240,125,70,76,110,...d,247])}));
   }};
   const access=new EventTarget();access.sysexEnabled=true;access.inputs=new Map([['in',input]]);access.outputs=new Map([['out',out]]);window.__midi={access,input,out};return access;
  }});
 });
 const tap=id=>page.locator(id).tap();
 const waitText=(id,s)=>page.waitForFunction(([id,s])=>document.querySelector(id).textContent.includes(s),[id,s]);
 const noOverflow=()=>page.evaluate(()=>({width:document.documentElement.clientWidth,scroll:document.documentElement.scrollWidth})).then(x=>assert.ok(x.scroll<=x.width+1,JSON.stringify(x)));
 await page.goto('http://127.0.0.1:'+server.address().port+'/');
 await waitText('#status','Ready.');await noOverflow();
 assert.equal(await page.locator('#kit-manual-controls').evaluate(e=>e.open),true);
 await tap('#connect');await waitText('#status','Connected:');
 await tap('[data-tab=user]');await noOverflow();
 await waitText('#summary','1 / 8 USER kits');
 await tap('#add-bank');await page.locator('#kit-list .kit-check').first().waitFor({state:'visible'});assert.equal(await page.locator('.kit-check').count(),1);
 await page.locator('.kit-check').first().tap();assert.match(await page.locator('#kit-selected').textContent(),/1 selected/);
 await page.locator('#kit-list .touch-rename').first().tap();
 const rename=page.locator('#kit-list .inline-name input:not([type=checkbox])').first();
 await rename.fill('TOUCH KIT');await rename.press('Enter');
 assert.equal(await rename.inputValue(),'TOUCH KIT');
 await page.selectOption('#kit-target','1');await tap('#queue-kits');assert.match(await page.locator('#queue-count').textContent(),/1 changes/);
 await tap('#apply');await page.locator('#modal').getByRole('button',{name:'Write to FM1',exact:true}).tap();await waitText('#status','All changes written and verified');
 await tap('[data-tab=samples]');await noOverflow();
 await tap('#sample-read');await waitText('#sample-status','Read and verified');
 assert.equal(await page.locator('#sample-rows tr').count(),16);
 assert.match(await page.locator('#sample-count').textContent(),/16 \/ 16/);
 const previousCount=await page.locator('#sample-count').textContent();
 const wav=Buffer.alloc(44+1600);wav.write('RIFF',0);wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);wav.writeUInt32LE(8000,24);wav.writeUInt32LE(16000,28);wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(1600,40);for(let i=44;i<wav.length;i+=2)wav.writeInt16LE(1000,i);
 await page.selectOption('#sample-rate','8000');
 const chooser=page.waitForEvent('filechooser');await page.locator('#sample-rows tr').first().getByRole('button',{name:/Replace|Import/}).tap();await (await chooser).setFiles({name:'PHONE HIT.wav',mimeType:'audio/wav',buffer:wav});
 await waitText('#sample-status','Staged sample 1');
 assert.equal(await page.locator('#sample-rows tr').first().locator('input').inputValue(),'PHONE HIT');
 assert.equal(await page.locator('#sample-count').textContent(),previousCount);
 const dl=page.waitForEvent('download');await tap('#sample-save');const downloaded=await dl;const saved=JSON.parse(readFileSync(await downloaded.path(),'utf8'));
 assert.equal(saved.slots[0].name,'PHONE HIT');assert.equal(Buffer.from(saved.slots[0].pcm,'base64').length,800);
 if(await page.locator('#sample-usb').count()){
  page.once('dialog',d=>d.accept('808.SMP'));
  const usbDownload=page.waitForEvent('download');await tap('#sample-usb');const file=await usbDownload;
  assert.equal(file.suggestedFilename(),'808.SMP');
  const binary=new Uint8Array(readFileSync(await file.path()));
  const expected=await page.evaluate(async saved=>{
   const {encodeSampleBank}=await import('./drums-sample-core.mjs');
   const slots=saved.slots.map(s=>s&&({name:s.name,rate:s.rate,pcm:Int8Array.from(atob(s.pcm),x=>x.charCodeAt(0))}));
   return Array.from(encodeSampleBank(slots,392704));
  },saved);
  assert.deepEqual(binary,Uint8Array.from(expected));await waitText('#sample-status','MASHINA-SEQUENCER');
  // Clear the staging area, then restore the exported bank under an
  // arbitrary mixed-case filename with a generic Android MIME type.
  page.once('dialog',d=>d.accept());await tap('#sample-clear');
  await waitText('#sample-status','Sample staging cleared');
  const chooseBank=async(name,buffer)=>{
   const picker=page.waitForEvent('filechooser');await tap('#sample-open');
   await (await picker).setFiles({name,mimeType:'application/octet-stream',buffer:Buffer.from(buffer)});
  };
  await chooseBank('Industrial.SmP',binary);
  await waitText('#sample-status','SMP bank loaded: Industrial.SmP');
  assert.equal(await page.locator('#sample-rows tr').first().locator('input').inputValue(),'PHONE HIT');
  assert.equal(await page.locator('#sample-count').textContent(),previousCount);
  const bad=binary.slice();bad[bad.length-1]^=1;
  await chooseBank('bad.SMP',bad);
  await waitText('#sample-status','Invalid sample bank checksum');
  assert.equal(await page.locator('#sample-rows tr').first().locator('input').inputValue(),'PHONE HIT');
  // Compare every slot and audio byte after import, including empty slots.
  const importedDownload=page.waitForEvent('download');await tap('#sample-save');
  assert.deepEqual(JSON.parse(readFileSync(await (await importedDownload).path(),'utf8')),saved);

 }
 await tap('#sample-write');await page.getByRole('button',{name:'Write samples',exact:true}).tap();await waitText('#sample-status','Sample bank written and verified');
 await tap('#sample-read');await page.getByRole('button',{name:'Read samples',exact:true}).tap();await waitText('#sample-status','Read and verified');
 assert.equal(await page.locator('#sample-rows tr').first().locator('input').inputValue(),'PHONE HIT');
 await tap('[data-tab=sequences]');await tap('#seq-read');await waitText('#seq-status','verified');await noOverflow();
 await page.selectOption('#seq-kind','Song');assert.equal(await page.locator('#seq-rows tr').count(),1);
 await page.locator('#seq-rows input[type=checkbox]').tap();assert.equal(await page.locator('#seq-export').isEnabled(),true);
 const dl2=page.waitForEvent('download');await tap('#seq-export');await page.getByRole('button',{name:'Save',exact:true}).tap();const seq=JSON.parse(readFileSync(await (await dl2).path(),'utf8'));assert.equal(seq.objects.length,25);
 await page.setViewportSize({width:782,height:361});await noOverflow();await tap('[data-tab=samples]');await noOverflow();
 mkdirSync('build/mobile-screens',{recursive:true});await page.screenshot({path:'build/mobile-screens/samples-landscape.png',fullPage:true});
 await page.setViewportSize({width:360,height:800});await page.screenshot({path:'build/mobile-screens/samples-portrait.png',fullPage:true});

 // Exercise the actual desktop media queries (a resized touch page does
 // not do this), including a short window below the old height breakpoint.
 const desktop=await browser.newPage({viewport:{width:1366,height:768}});
 desktop.setDefaultTimeout(30000);
 await desktop.goto('http://127.0.0.1:'+server.address().port+'/');
 await desktop.waitForFunction(()=>document.querySelector('#status').textContent.includes('Ready.'));
 await desktop.locator('[data-tab=samples]').click();
 const desktopSampleFile=desktop.waitForEvent('filechooser');
 await desktop.locator('#sample-open').click();
 await (await desktopSampleFile).setFiles(await downloaded.path());
 await desktop.waitForFunction(()=>document.querySelector('#sample-rows input')?.value==='PHONE HIT');
 await desktop.locator('[data-tab=sequences]').click();
 const desktopSeqFile=desktop.waitForEvent('filechooser');
 await desktop.locator('#seq-open').click();
 await (await desktopSeqFile).setFiles({name:'desktop-sequences.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(seq))});
 await desktop.waitForFunction(()=>document.querySelectorAll('#seq-rows tr').length>0);
 for(const [width,height] of [[1920,1080],[1366,768],[1280,720],[1200,650],[1024,768],[800,700]]){
  await desktop.setViewportSize({width,height});
  await desktop.locator('.connection-help').evaluate(e=>e.open=true);
  for(const tab of ['backup','user','samples','sequences']){
   await desktop.locator('[data-tab='+tab+']').click();
   const problems=await desktop.evaluate(()=>{
    const errors=[],rect=e=>e.getBoundingClientRect(),section=document.querySelector('section[id^="tab-"]:not([hidden])'),footer=document.querySelector('footer');
    if(!section)return ['No visible tab'];
    if(document.documentElement.scrollWidth>document.documentElement.clientWidth+1)errors.push('page horizontal overflow');
    if(rect(section).bottom>rect(footer).top+1)errors.push('section overlaps footer');
    if(rect(document.querySelector('#status')).bottom>rect(section).top+1)errors.push('status overlaps section');
    if(section.scrollHeight>section.clientHeight+1)errors.push('section vertical overflow');
    for(const p of section.querySelectorAll('.panel')){
     if(!p.getClientRects().length)continue;
     if(rect(p).bottom>rect(footer).top+1)errors.push('panel overlaps footer');
    }
    for(const td of section.querySelectorAll('.sample-table td')){
     for(const control of td.querySelectorAll('input,button')){
      if(rect(control).right>rect(td).right+1||rect(control).left<rect(td).left-1)errors.push('control overlaps adjacent cell');
     }
    }
    return errors;
   });
   assert.deepEqual(problems,[],width+'x'+height+' '+tab+': '+problems.join(', '));
  }
 }
 await desktop.close();
 console.log('PASS: desktop library layout across six viewport sizes and all four tabs');
 const wake=await page.evaluate(()=>window.__wake);assert.ok(wake.acquired>=5);assert.equal(wake.acquired,wake.released);
 await page.evaluate(()=>{window.__midi.input.state='disconnected';window.__midi.access.dispatchEvent(new Event('statechange'));});
 await waitText('#status','FM1 disconnected');assert.equal(await page.locator('#sample-write').isDisabled(),true);
 assert.deepEqual(errors,[]);
 console.log('PASS: Android-sized touch layout, kit rename/selection/queue, sample file chooser, WAV conversion, JSON download, real WASM sample write/readback, song dependency export, wake lock and disconnect');
}catch(e){console.error('Mobile acceptance failed:',e);const pages=browser.contexts().flatMap(c=>c.pages());for(const p of pages){console.error(await p.locator('body').innerText());mkdirSync('build/mobile-screens',{recursive:true});await p.screenshot({path:'build/mobile-screens/failure.png',fullPage:true}).catch(()=>{});}throw e;}finally{await browser.close();server.close();}
