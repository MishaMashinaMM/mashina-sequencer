/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
async function boot(flash){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(flash)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(flash);
 e.web_boot();e.web_master(700);return e;
}
let e=await boot();assert.equal(e.web_ud_classic_enabled(),1);assert.equal(e.web_ud_model_count(),7);
assert.equal(e.web_ud_library_slots(),32);assert.equal(e.web_ud_library_user_slots(),16);
function run(n=100){let sum=[0,0];for(let i=0;i<n;i++){e.web_render(128);for(let ch=0;ch<2;ch++){const p=ch?e.web_out_r():e.web_out_l();for(const v of new Float32Array(e.memory.buffer,p,128)){assert.ok(Number.isFinite(v));sum[ch]+=Math.abs(v);}}}return sum;}
function set(t,p,l,f,v){assert.equal(e.web_ud_track_set(t,p,l,f,v),0);}
function get(t,p,l,f){return e.web_ud_track_get(t,p,l,f);}
run(900);for(let t=0;t<4;t++)e.web_ud_track_rx(t,t+1);
const defaults=[64,64,0,64,64,64,0,0];
for(let m of [21,22])for(let k=0;k<16;k++){
 e.web_ud_device_panic();run(4);
 set(0,0,0,2,m);set(0,0,0,3,k);set(0,0,1,1,0);
 assert.deepEqual(defaults.map((_,i)=>get(0,0,0,16+i)),defaults);
 for(let f=12;f<16;f++)set(0,0,0,f,0);
 set(0,0,0,5,-64);set(0,0,0,6,0);
 e.web_ud_device_midi(1,0x90,36,100);
 const a=run(24);assert.ok(a[0]>0,'silent '+m+'/'+k);
 assert.equal(e.web_ud_track_set(0,0,0,3,16),1);
 for(let i=0;i<8;i++){set(0,0,0,16+i,23+i*11);assert.equal(get(0,0,0,16+i),23+i*11);}
 e.web_ud_device_panic();run(4);
}
console.log('PASS: 32 sounds audible through integrated mixer; eight patch fields and bounds');
// Test a long, isolated cymbal through the real mixer, not just a live flag.
for(const k of [9,10,15]){
 e.web_ud_device_panic();run(20);set(0,0,0,2,22);set(0,0,0,3,k);
 for(let f=12;f<16;f++)set(0,0,0,f,0);
 set(0,0,0,5,0);set(0,0,0,6,0);
 e.web_ud_device_midi(1,0x90,36,120);e.web_ud_device_midi(1,0x80,36,0);
 const early=run(86)[0];run(86);const late=run(k===15?30:172)[0];
 assert.ok(early>0&&late>early*0.005,'cymbal tail '+k+' '+late+'/'+early);
}
e.web_ud_device_panic();run(100);
console.log('PASS: actual mixer sustains isolated cymbals after Note Off');
e.web_ud_device_cores(2);
set(0,0,0,2,21);set(0,0,0,3,0);set(0,0,0,5,-64);
set(0,0,1,2,22);set(0,0,1,3,10);set(0,0,1,1,1);set(0,0,1,5,64);set(0,0,1,7,20);
set(0,0,0,12,30);set(0,0,1,13,50);set(0,0,1,14,50);
e.web_ud_device_midi(1,0x90,36,120);
let a=run(3);assert.ok(a[0]>0);assert.equal(e.web_ud_device_source(1),2);
let mask=0,fx=0;for(let i=0;i<40;i++){a=run(1);mask|=e.web_ud_device_core_mask();fx|=e.web_ud_device_fx_input();}
assert.ok(mask);assert.ok(fx&6);e.web_ud_device_panic();run(100);
console.log('PASS: mixed-model A/B, delay offset, FX and dual-core scheduling');
for(let t=0;t<4;t++){
 for(let p=0;p<16;p++)for(let l=0;l<2;l++){
  set(t,p,l,2,21+((t+l)&1));set(t,p,l,3,p);set(t,p,l,1,1);
  for(let i=0;i<8;i++)set(t,p,l,16+i,(t*23+p*7+l*11+i*3)%128);
 }
 assert.equal(e.web_ud_capture_track(t,t,0),0);
}
assert.equal(e.web_ud_capture_project(0,0),0);
function check(){for(let t=0;t<4;t++)for(let p=0;p<16;p++)for(let l=0;l<2;l++){
 assert.equal(get(t,p,l,2),21+((t+l)&1));assert.equal(get(t,p,l,3),p);
 for(let i=0;i<8;i++)assert.equal(get(t,p,l,16+i),(t*23+p*7+l*11+i*3)%128);
}}
check();set(0,0,0,2,10);assert.equal(e.web_ud_project_recall(0,0),0);check();
e.web_ud_device_store(1);run(200);assert.equal(e.web_ud_device_store_status(),2);
const flash=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
e=await boot(flash);check();assert.equal(e.web_ud_project_recall(0,0),0);check();
console.log('PASS: all classic patch bytes survive kit slots, section recall, full performance and reboot');

// Independent UI fixture: HOME and SEL use actual panel events.
e=await boot();run(900);
const button=n=>{e.web_buttons(1<<n);run(20);e.web_buttons(0);run(20);};
const screen=()=>new Uint16Array(e.memory.buffer,e.web_screen(),240*240).slice();

 // HOME and SEL are distinct physical controls, with no long-press secondary action.
const oldPage=e.web_ud_ui_state(0);
button(6);assert.equal(e.web_ud_ui_state(1),1);
const hp=e.web_ud_ui_state(2);const hs=screen();
e.web_enc(0,1);run(20);assert.equal(e.web_ud_ui_state(2),Math.min(hp+1,2));assert.notDeepEqual(screen(),hs);
e.web_buttons(1<<6);run(400);assert.equal(e.web_ud_ui_state(1),0);
e.web_buttons(0);run(20);assert.equal(e.web_ud_ui_state(0),oldPage);
e.web_buttons(1<<6);run(400);assert.equal(e.web_ud_ui_state(1),1);
e.web_buttons(0);run(20);assert.equal(e.web_ud_ui_state(1),1);
// Three complete pages, each with four unique settings/actions.
e.web_enc(0,-10);run(20);assert.equal(e.web_ud_ui_state(2),0);
const menuRows=[];
for(let p=0;p<3;p++){
 assert.equal(e.web_ud_ui_state(2),p);
 for(let k=0;k<4;k++){
  const row=e.web_ud_menu_row(p,k);assert.ok(row<255);menuRows.push(row);
 }
 if(p<2){e.web_enc(0,1);run(20);}
}
assert.equal(new Set(menuRows).size,12);
assert.equal(e.web_ud_menu_row(3,0),255);
e.web_enc(0,10);run(20);assert.equal(e.web_ud_ui_state(2),2);
e.web_enc(1,-1);run(20);assert.equal(e.web_ud_ui_state(2),1);
e.web_enc(1,-1);run(20);assert.equal(e.web_ud_ui_state(2),0);
e.web_enc(1,2);run(20);assert.equal(e.web_ud_ui_state(2),2);
e.web_enc(6,1);run(20);button(13);assert.equal(e.web_ud_ui_state(1),2);
button(12);assert.equal(e.web_ud_ui_state(1),1);
button(1);assert.equal(e.web_ud_ui_state(1),0);assert.equal(e.web_ud_ui_state(0),0);
const pt=e.web_ud_glo_state(1,0,0),pp=e.web_ud_ui_state(3),pl=e.web_ud_ui_state(4);
const note0=e.web_ud_track_get(pt,pp,pl,0);
e.web_enc(3,1);run(20);assert.equal(e.web_ud_track_get(pt,pp,pl,0),Math.min(127,note0+1));
e.web_enc(3,-1);run(20);
e.web_enc(5,100);run(20);assert.equal(e.web_ud_track_get(pt,pp,pl,2),23);
e.web_enc(6,100);run(20);assert.equal(e.web_ud_track_get(pt,pp,pl,3),15);
e.web_enc(5,-1);run(20);assert.equal(e.web_ud_track_get(pt,pp,pl,2),22);
e.web_enc(6,15);run(20);assert.equal(e.web_ud_track_get(pt,pp,pl,3),15);
console.log('PASS: HOME menu press/hold, About navigation, SEL four original grid controls');

 // Every DRUMS panel button uses only full/idle levels, not legacy
// page families, breathing or inverted transport indicators.
e=await boot();run(900);
const allPanel=(1<<14)-1;
const ledState=bits=>{
 assert.equal(e.web_lit_buttons(),bits);
 assert.equal(e.web_dim_buttons(),allPanel&~bits);
 assert.equal(e.web_breath_buttons(),0);
};
ledState(1<<5); // boots to GLO, not inherited HOME
for(const b of [0,1,2,3,4,5,7,8,9]){
 button(b);ledState(1<<b);
}
// HOME and REC overlays replace the previous page's LED.
button(6);ledState(1<<6);
button(6);ledState(1<<9);
button(11);ledState(1<<11);
e.web_buttons(1<<12);run(20);ledState((1<<11)|(1<<12));
e.web_buttons(0);run(20);ledState(1<<11);
button(11);ledState(1<<9);
button(10);ledState((1<<9)|(1<<10));
button(12);ledState((1<<9)|(1<<10)|(1<<12));
button(13);ledState((1<<9)|(1<<10)|(1<<13));
button(7);ledState((1<<7)|(1<<10));
button(9);ledState((1<<9)|(1<<10)|(1<<13));
button(10);ledState(1<<9);
// Held momentary buttons return to idle on release, including at HOME.
button(6);ledState(1<<6);
for(const b of [12,13]){
 e.web_buttons(1<<b);run(20);ledState((1<<6)|(1<<b));
 e.web_buttons(0);run(20);ledState(1<<6);
}
// All legacy glow values keep the panel state semantics; only the LOW
// option changes the regular button glow. Piano keys remain independent.
for(const mode of [0,1,2,3]){
 e.web_ud_led_mode(mode);run(10);ledState(1<<6);
 assert.equal(e.web_dim_level(),mode===3?1:0);
 assert.equal(e.web_ud_mid_buttons(),mode===3?0:allPanel&~(1<<6));
}
e.web_ud_led_mode(0);run(10);
console.log('PASS: all DRUMS panel buttons share active/held vs idle brightness, overlays, bank states and glow modes');

// Actual panel workflow for all eight FX screens.
e=await boot();run(900);button(0);
assert.equal(e.web_ud_fx_pages(),8);assert.equal(e.web_ud_fx_page(),0);
const origPad=e.web_ud_track_get(0,0,0,12);
e.web_enc(3,25);run(20);assert.equal(e.web_ud_track_get(0,0,0,12),origPad+25);
const counts=[0,3,4,4,2,4,4,3];
const originalValues=[],newValues=[];
const readFX=()=>Array.from({length:7},(_,j)=>Array.from({length:counts[j+1]},(_,k)=>e.web_ud_fx_value(j+1,k)));
const orig=readFX();
for(let p=1;p<8;p++){
 e.web_enc(0,1);run(20);assert.equal(e.web_ud_fx_page(),p);
 for(let k=0;k<4;k++){
   const old=e.web_ud_fx_value(p,k);
   if(k>=counts[p]){assert.equal(old,-32768);continue;}
   e.web_enc(3+k,1);run(20);
   let now=e.web_ud_fx_value(p,k);
   if(now===old){e.web_enc(3+k,-1);run(20);now=e.web_ud_fx_value(p,k);}
   assert.notEqual(now,old,'global FX knob '+p+'/'+k);
 }
}
const edited=readFX();assert.notDeepEqual(edited,orig);
assert.equal(e.web_ud_track_get(0,0,0,12),origPad+25,'global editing must not edit sends');
button(0);assert.equal(e.web_ud_fx_page(),0);
const initialPad=e.web_ud_ui_state(3),initialLayer=e.web_ud_ui_state(4);
e.web_enc(2,3);run(20);assert.equal(e.web_ud_fx_page(),0);assert.equal(e.web_ud_ui_state(3),initialPad+3);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_ui_state(4),1);assert.equal(e.web_ud_fx_page(),0);
e.web_enc(0,1);run(20);assert.equal(e.web_ud_fx_page(),1);
e.web_enc(2,7);run(20);assert.equal(e.web_ud_fx_page(),1);assert.equal(e.web_ud_ui_state(3),initialPad+3);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_fx_page(),2);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_fx_page(),5);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_fx_page(),7);
for(let p=7;p>=1;p--){
 assert.equal(e.web_ud_fx_page(),p);
 e.web_enc(2,-2);run(20);assert.equal(e.web_ud_fx_page(),p);assert.equal(e.web_ud_ui_state(3),initialPad+3);
 e.web_enc(0,-1);run(20);
}
assert.equal(e.web_ud_fx_page(),0);assert.equal(e.web_ud_ui_state(4),1);
e.web_enc(2,-3);run(20);e.web_enc(1,-1);run(20);
assert.equal(e.web_ud_ui_state(3),initialPad);assert.equal(e.web_ud_ui_state(4),initialLayer);
button(1);button(0);assert.equal(e.web_ud_fx_page(),0);
e.web_enc(0,5);run(20);button(1);button(0);assert.equal(e.web_ud_fx_page(),5,'FX restores last page');
e.web_enc(0,-5);run(20);
console.log('PASS: SELECT only pages, PRESETS only pad on page one, ALGORITHM layer/group navigation and FX page memory');
console.log('PASS: eight FX pages, original parameters, separate layer sends and global controls');
for(let t=0;t<4;t++)assert.equal(e.web_ud_capture_track(t,t,0),0);
assert.equal(e.web_ud_capture_project(0,0),0);
e.web_ud_device_store(1);run(200);assert.equal(e.web_ud_device_store_status(),2);
const image=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
e=await boot(image);assert.deepEqual(readFX(),edited,'global FX persist in complete performance');
run(900);button(0);button(0);
e.web_enc(3,5);run(20);assert.notDeepEqual(readFX(),edited);
assert.equal(e.web_ud_project_recall(0,0),0);assert.deepEqual(readFX(),edited,'global FX recall with section');
console.log('PASS: global FX survive power cycle and project section recall without changing record sizes');
// Test all six distortion types via actual audio rather than a stored value.
const captureDist=async type=>{
 e=await boot();run(900);button(0);button(0);
 e.web_enc(3,100);run(20);e.web_enc(4,type);run(20);
 assert.equal(e.web_ud_fx_value(1,1),type);
 e.web_ud_device_midi(1,0x99,36,120);
 const pcm=[];
 for(let i=0;i<48;i++){e.web_render(128);pcm.push(...new Float32Array(e.memory.buffer,e.web_out_l(),128));}
 assert.ok(pcm.some(x=>Math.abs(x)>0.00001));assert.ok(pcm.every(Number.isFinite));
 return pcm;
};
const wave=[];
for(let t=0;t<6;t++)wave.push(await captureDist(t));
for(let t=1;t<6;t++){
 let diff=0;for(let i=0;i<wave[t].length;i++)diff+=Math.abs(wave[t][i]-wave[0][i]);
 assert.ok(diff>0.001,'distortion algorithm '+t);
}
console.log('PASS: all six global distortion types change actual audio');

 // ENV: same card renderer, shared selection header, three pages, separate LFO.
e=await boot();run(900);button(2);
assert.equal(e.web_ud_ui_state(0),1);
e.web_enc(2,1);run(20);assert.equal(e.web_ud_ui_state(3),1);
// The emulator framebuffer stores RGB565 in LCD byte order.
const rgb=(r,g,b)=>{const c=((r>>3)<<11)|((g>>2)<<5)|(b>>3);return ((c&255)<<8)|(c>>8);};
let envScreen=screen();
const pix=(s,p,l)=>s[(31+16*l+1)*240+8+14*p+1];
assert.equal(pix(envScreen,1,0),rgb(242,66,12));
assert.equal(pix(envScreen,0,0),rgb(82,82,82));
assert.equal(pix(envScreen,1,1),0);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_ui_state(4),1);
envScreen=screen();assert.equal(pix(envScreen,1,1),rgb(242,66,12));assert.equal(pix(envScreen,1,0),0);
// A disabled selected layer becomes highlighted immediately upon enabling.
e.web_enc(3,1);run(20);assert.equal(e.web_ud_track_get(0,1,1,1),1);assert.equal(pix(screen(),1,1),rgb(242,66,12));
const mixFields=[1,4,5,6],velFields=[9,10,8,7];
function editEnv(fields){
 for(let k=0;k<4;k++){
  const field=fields[k],old=e.web_ud_track_get(0,1,1,field);
  e.web_enc(3+k,1);run(20);
  let now=e.web_ud_track_get(0,1,1,field);
  if(now===old){e.web_enc(3+k,-1);run(20);now=e.web_ud_track_get(0,1,1,field);}
  assert.notEqual(now,old,'ENV field '+field);
 }
}
editEnv(mixFields);const header=screen().slice(0,240*64);
e.web_enc(0,1);run(20);assert.equal(e.web_ud_ui_state(0),2);
assert.deepEqual(screen().slice(0,240*64),header);
editEnv(velFields);
button(3);assert.equal(e.web_ud_ui_state(0),8);
assert.deepEqual(screen().slice(0,240*64),header);
editEnv([49,50,51,52]);
for(const f of [49,50,51,52])assert.notEqual(get(0,1,0,f),get(0,1,1,f));
button(2);assert.equal(e.web_ud_ui_state(0),2); // restore VELOCITY after LFO
e.web_enc(0,1);run(20);assert.equal(e.web_ud_ui_state(0),7);
assert.deepEqual(screen().slice(0,240*64),header);
editEnv([46,47,48,45]);
for(const f of [45,46,47])assert.equal(e.web_ud_track_get(0,1,0,f),e.web_ud_track_get(0,1,1,f));
assert.notEqual(e.web_ud_track_get(0,1,0,48),e.web_ud_track_get(0,1,1,48));
button(2);assert.equal(e.web_ud_ui_state(0),1);
e.web_enc(0,2);run(20);assert.equal(e.web_ud_ui_state(0),7);
e.web_enc(0,-1);run(20);assert.equal(e.web_ud_ui_state(0),2);
button(1);button(2);assert.equal(e.web_ud_ui_state(0),2);
assert.equal(e.web_ud_ui_state(3),1);assert.equal(e.web_ud_ui_state(4),1);
console.log('PASS: ENV three pages, all twelve controls, matrix colours, persistent selection and independent LFO layer controls');

 // Shared pad matrix, compact cards and encoder roles on SEL, ENV and PAD FX.
e=await boot();run(900);for(let p=0;p<16;p++)e.web_ud_track_set(0,p,1,1,1);button(1);
e.web_enc(0,7);run(20);assert.equal(e.web_ud_ui_state(3),0);assert.equal(e.web_ud_ui_state(0),0);
let drawsBefore=e.web_screen_draws();
e.web_enc(2,15);run(20);assert.equal(e.web_ud_ui_state(3),15);
assert.ok(e.web_screen_draws()-drawsBefore<=7,'pad navigation updates only changed regions');
drawsBefore=e.web_screen_draws();
e.web_enc(1,1);run(20);assert.equal(e.web_ud_ui_state(4),1);
assert.ok(e.web_screen_draws()-drawsBefore<=7,'layer navigation updates only changed regions');
const sharedHeader=screen().slice(0,240*64);
assert.equal(pix(screen(),15,1),rgb(242,66,12));
assert.equal(pix(screen(),0,1),rgb(82,82,82));
assert.equal(pix(screen(),15,0),0);
button(2);assert.deepEqual(screen().slice(0,240*64),sharedHeader);
e.web_enc(0,1);run(20);assert.equal(e.web_ud_ui_state(0),2);assert.deepEqual(screen().slice(0,240*64),sharedHeader);
button(0);assert.equal(e.web_ud_fx_page(),0);assert.deepEqual(screen().slice(0,240*64),sharedHeader);
e.web_enc(2,-7);run(20);assert.equal(e.web_ud_ui_state(3),8);
e.web_enc(1,-1);run(20);assert.equal(e.web_ud_ui_state(4),0);
assert.equal(pix(screen(),8,0),rgb(242,66,12));assert.equal(pix(screen(),15,0),rgb(82,82,82));
const newHeader=screen().slice(0,240*64);
e.web_enc(0,1);run(20);assert.equal(e.web_ud_fx_page(),1);
e.web_enc(0,-1);run(20);assert.equal(e.web_ud_fx_page(),0);assert.deepEqual(screen().slice(0,240*64),newHeader);
button(1);assert.deepEqual(screen().slice(0,240*64),newHeader);
console.log('PASS: identical SEL, ENV, PAD FX matrix pixels and shared SELECT/PRESETS/ALGORITHM roles');

 // OFF keeps a black outline and grey lettering, with a visible red cursor when selected.
e=await boot();run(900);button(2);
const border=(s,p,l)=>s[(31+16*l)*240+8+14*p];
const cell=(s,p,l)=>Array.from({length:14},(_,y)=>Array.from(s.slice((31+16*l+y)*240+8+14*p,(31+16*l+y)*240+8+14*p+13))).flat();
const offB=cell(screen(),0,1);
assert.equal(border(screen(),0,1),0);
const enabledBorder=border(screen(),0,0);assert.notEqual(enabledBorder,0);
e.web_enc(1,1);run(20);assert.equal(pix(screen(),0,1),rgb(242,66,12));assert.equal(border(screen(),0,1),0);
const selectedOffB=cell(screen(),0,1);assert.notDeepEqual(selectedOffB,offB);
e.web_enc(3,1);run(20);assert.equal(pix(screen(),0,1),rgb(242,66,12));assert.equal(border(screen(),0,1),enabledBorder);
e.web_enc(3,-1);run(20);assert.deepEqual(cell(screen(),0,1),selectedOffB);
e.web_enc(1,-1);run(20);e.web_enc(3,-1);run(20);
assert.equal(border(screen(),0,0),0);assert.equal(pix(screen(),0,0),rgb(242,66,12));
e.web_enc(2,1);run(20);assert.equal(border(screen(),0,0),0);assert.equal(pix(screen(),0,0),0);assert.equal(pix(screen(),1,0),rgb(242,66,12));
button(1);e.web_enc(4,-1);run(20);
for(let l=0;l<2;l++){assert.equal(border(screen(),1,l),0);assert.equal(pix(screen(),1,l),l===0?rgb(242,66,12):0);}
const muted=screen().slice(0,240*64);
button(0);assert.deepEqual(screen().slice(0,240*64),muted);
button(2);assert.deepEqual(screen().slice(0,240*64),muted);
button(1);e.web_enc(4,1);run(20);assert.equal(pix(screen(),1,0),rgb(242,66,12));assert.equal(border(screen(),1,1),0);
console.log('PASS: disabled layers and pads retain black borders and grey text, selected OFF cells show red cursor');

 // EDIT uses exactly the same matrix as SEL/ENV, across all engines.
e=await boot();run(900);
const editModels=[10,15,20,21,22];
const editFields=[
 [16,17,18,19,20,21,22,25,41,42,43,44,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40],
 [16,17,18,19,20,21,22,23,24,25],
 [16,17,18,19,20,21,22,23],
 [16,17,18,19,20,21,22,23],
 [16,17,18,19,20,21,22,23]];
for(let m=0;m<editModels.length;m++)e.web_ud_track_set(0,m,0,2,editModels[m]);
e.web_ud_track_set(0,0,1,2,21);
button(1);const editHeader=screen().slice(0,240*64);
button(4);assert.equal(e.web_ud_ui_state(0),4);assert.equal(e.web_ud_ui_state(6),0);
assert.deepEqual(screen().slice(0,240*64),editHeader);
for(let m=0;m<editModels.length;m++){
 if(m){e.web_enc(2,1);run(20);}
 assert.equal(e.web_ud_ui_state(3),m);assert.equal(e.web_ud_ui_state(4),0);
 e.web_enc(0,-20);run(20);assert.equal(e.web_ud_ui_state(6),0);
 const fields=editFields[m];
 for(let p=0;p<Math.ceil(fields.length/4);p++){
  assert.equal(e.web_ud_ui_state(6),p);
  for(let k=0;k<4&&p*4+k<fields.length;k++){
   let f=fields[p*4+k],old=e.web_ud_track_get(0,m,0,f);
   e.web_enc(3+k,1);run(20);
   if(e.web_ud_track_get(0,m,0,f)===old){e.web_enc(3+k,-1);run(20);}
   assert.notEqual(e.web_ud_track_get(0,m,0,f),old,'EDIT model '+m+' field '+f);
  }
  if(p+1<Math.ceil(fields.length/4)){e.web_enc(0,1);run(20);}
 }
 e.web_enc(0,10);run(20);assert.equal(e.web_ud_ui_state(6),Math.ceil(fields.length/4)-1);
 assert.equal(e.web_ud_ui_state(3),m);
}
e.web_enc(2,-5);run(20);assert.equal(e.web_ud_ui_state(3),0);
e.web_enc(0,5);run(20);assert.equal(e.web_ud_ui_state(6),6);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_ui_state(4),1);assert.equal(e.web_ud_ui_state(6),1);
assert.equal(border(screen(),0,1),0);assert.equal(pix(screen(),0,1),rgb(242,66,12));
button(2);const disabledHeader=screen().slice(0,240*64);
button(4);assert.deepEqual(screen().slice(0,240*64),disabledHeader);
assert.equal(e.web_ud_ui_state(6),1); // restore the last valid EDIT page
e.web_enc(0,-1);run(20);assert.equal(e.web_ud_ui_state(6),0);
assert.equal(e.web_ud_ui_state(3),0);assert.equal(e.web_ud_ui_state(4),1);
console.log('PASS: shared EDIT matrix and encoders, all five synthesis engines and 61 controls, disabled layers and page bounds');

 // REC: original capture and range/toggle/reverse/on-off workflows on real MIDI queue.
e=await boot();run(900);button(1);
e.web_ud_track_set(0,0,0,2,21);
button(11);assert.equal(e.web_ud_macro_state(1),1);
button(13);assert.equal(e.web_ud_macro_state(2),1);
// CC 3 is unreserved, capture channel 2 over USB.
e.web_ud_device_midi(1,0xb1,3,37);run(20);assert.equal(e.web_ud_macro_state(2),2);assert.equal(e.web_ud_macro_state(1),0);
button(4);e.web_enc(3,1);run(100);assert.equal(e.web_ud_macro_state(0),1);assert.equal(e.web_ud_macro_state(1),1);
const macros=()=>new Uint8Array(e.memory.buffer,e.web_ud_macro_rows(),224).slice();
assert.deepEqual(Array.from(macros().slice(0,7)),[3,1,4,16,4,0,127]);
const dest=()=>e.web_ud_track_get(0,0,0,16);
e.web_ud_device_midi(2,0xb1,3,97);run(20);assert.equal(dest(),97);
e.web_ud_device_midi(3,0xb0,3,11);run(20);assert.equal(dest(),97);
e.web_ud_device_midi(4,0xb1,3,23);run(20);assert.equal(dest(),23);
// Endpoints 20/100, range then toggle+reverse, enable and disable.
e.web_enc(4,20);run(20);e.web_enc(5,-27);run(20);
assert.equal(macros()[5],20);assert.equal(macros()[6],100);
e.web_ud_device_midi(1,0xb1,3,127);run(20);assert.equal(dest(),100);
e.web_enc(3,1);run(20);e.web_enc(6,1);run(20);
e.web_ud_device_midi(1,0xb1,3,10);run(20);assert.equal(dest(),100);
e.web_ud_device_midi(1,0xb1,3,100);run(20);assert.equal(dest(),20);
e.web_enc(1,-1);run(20);e.web_ud_device_midi(1,0xb1,3,0);run(20);assert.equal(dest(),20);
e.web_enc(1,1);run(20);e.web_ud_device_midi(1,0xb1,3,0);run(20);assert.equal(dest(),100);
e.web_ud_track_set(0,0,0,2,22);const different=dest();
e.web_ud_device_midi(1,0xb1,3,100);run(20);assert.equal(dest(),different);
e.web_ud_track_set(0,0,0,2,21);
e.web_ud_device_midi(1,0xb1,3,0);run(20);assert.equal(dest(),100);
const captured=macros();
e.web_ud_device_store(1);button(11);run(200);assert.equal(e.web_ud_device_store_status(),2);
const savedMacroFlash=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
e=await boot(savedMacroFlash);run(900);assert.deepEqual(macros(),captured);
for(let t=0;t<4;t++)assert.equal(e.web_ud_capture_track(t,t,0),0);
assert.equal(e.web_ud_capture_project(0,0),0);
button(11);button(12);button(13);assert.equal(e.web_ud_macro_state(0),0);
assert.equal(e.web_ud_project_recall(0,0),0);assert.deepEqual(macros(),captured);
button(11); // close REC if still open
button(1);
e.web_buttons(1<<11);run(400);e.web_buttons(0);run(30);
assert.equal(e.web_ud_macro_state(3),1);
button(1);assert.equal(e.web_ud_macro_state(4),1); // empty section B: mute
button(0);assert.equal(e.web_ud_macro_state(4),0); // section A
assert.deepEqual(macros(),captured);
e.web_buttons(1<<11);run(400);e.web_buttons(0);run(30);assert.equal(e.web_ud_macro_state(3),0);
console.log('PASS: REC capture, channel/transport isolation, range/toggle/reverse, enable, engine suspension, persistent macros and live recall');

// LFO: actual audio (pan on sustained classic cymbal), kit/project/NOR persistence.
e=await boot();run(900);for(let track=0;track<4;track++)e.web_ud_track_rx(track,track+1);
set(0,0,0,2,22);set(0,0,0,3,10);set(0,0,0,5,0);set(0,0,1,1,0);
for(let f=12;f<16;f++)set(0,0,0,f,0);
for(const [f,v] of [[49,1],[50,7],[51,19],[52,127]])set(0,0,0,f,v);
e.web_ud_device_midi(1,0x90,36,120);
const firstLfo=run(24);run(72);const secondLfo=run(24);
assert.ok(firstLfo[1]>firstLfo[0]*1.5,'trigger square initially pans right');
assert.ok(secondLfo[0]>secondLfo[1]*1.5,'trigger square later pans left');
e.web_ud_device_panic();run(100);
for(let track=0;track<4;track++){
 for(let p=0;p<16;p++)for(let l=0;l<2;l++){
  set(track,p,l,49,(p+l)%8);set(track,p,l,50,(p+track+l)%10);
  set(track,p,l,51,(p*3+l+track)%64);set(track,p,l,52,(p*7+l+track)%128);
 }
 assert.equal(e.web_ud_capture_track(track,track,0),0);
}
assert.equal(e.web_ud_capture_project(0,0),0);
function checkLfo(){for(let track=0;track<4;track++)for(let p=0;p<16;p++)for(let l=0;l<2;l++){
 assert.deepEqual([49,50,51,52].map(f=>get(track,p,l,f)),[(p+l)%8,(p+track+l)%10,(p*3+l+track)%64,(p*7+l+track)%128]);
}}
set(0,1,0,52,0);assert.equal(e.web_ud_project_recall(0,0),0);checkLfo();
e.web_ud_device_store(1);run(200);assert.equal(e.web_ud_device_store_status(),2);
const lfoFlash=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
e=await boot(lfoFlash);checkLfo();console.log('PASS: LFO timeline pan, per-layer settings, project recall and NOR restart');

// BANK MODE: actual panel events, LED exclusivity and all-track audio routing.
e=await boot();run(900);for(let track=0;track<4;track++){
 e.web_ud_track_rx(track,track+1);
 for(let l=0;l<2;l++){set(track,0,l,1,1);set(track,0,l,7,80);set(track,0,l,53,1);set(track,0,l,54,l===0?1:0);set(track,0,l,55,l===1?1:0);}
}
button(9);assert.equal(e.web_ud_ui_state(0),9);
const bankHeader=screen().slice(0,240*64);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_ui_state(4),1);
e.web_enc(4,1);run(20);assert.equal(get(0,0,1,54),1);e.web_enc(4,-1);run(20);
const maskBank=(1<<10)|(1<<12)|(1<<13);
const bankState=(v,led)=>{assert.equal(e.web_ud_bank_state(),v);assert.equal(e.web_lit_buttons()&maskBank,led);assert.equal(e.web_dim_buttons()&maskBank,maskBank&~led);};
button(12);bankState(0,0);
button(10);bankState(1,1<<10);
function hitAll(){for(let track=0;track<4;track++)e.web_ud_device_midi(1,0x90+track,36,120);run(1);}
function busyAll(n){for(let track=0;track<4;track++)assert.equal(e.web_ud_track_busy(track),n);}
hitAll();busyAll(2);
button(12);bankState(3,(1<<10)|(1<<12));busyAll(1);
e.web_ud_device_panic();run(10);hitAll();busyAll(1);
button(13);bankState(5,(1<<10)|(1<<13));busyAll(0);
hitAll();busyAll(1);
button(10);bankState(0,0);e.web_ud_device_panic();run(10);hitAll();busyAll(2);
e.web_ud_device_panic();run(10);
set(0,0,0,53,0);set(0,0,1,55,0);button(10);button(13);hitAll();assert.equal(e.web_ud_track_busy(0),1,'MODE OFF ignores banks');
e.web_ud_device_panic();run(10);set(0,0,0,1,0);hitAll();assert.equal(e.web_ud_track_busy(0),0,'bank never enables a disabled layer');
e.web_ud_device_panic();run(10);button(10);
for(let track=0;track<4;track++){
 for(let p=0;p<16;p++)for(let l=0;l<2;l++){
  set(track,p,l,53,(p+l)&1);set(track,p,l,54,(p+track)&1);set(track,p,l,55,(p+l+track+1)&1);
  set(track,p,l,6,(p*3+l)%49-24);
 }
 assert.equal(e.web_ud_capture_track(track,track,0),0);
}
assert.equal(e.web_ud_capture_project(0,0),0);
function checkBanks(){for(let track=0;track<4;track++)for(let p=0;p<16;p++)for(let l=0;l<2;l++){
 assert.deepEqual([53,54,55,6].map(f=>get(track,p,l,f)),[(p+l)&1,(p+track)&1,(p+l+track+1)&1,(p*3+l)%49-24]);
}}
set(0,0,0,54,1);assert.equal(e.web_ud_project_recall(0,0),0);checkBanks();
e.web_ud_device_store(1);run(200);assert.equal(e.web_ud_device_store_status(),2);
const bankFlash=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
e=await boot(bankFlash);run(900);checkBanks();bankState(0,0);
console.log('PASS: bank mode panel, LEDs, global layer filtering, disabled layers, kit/project/NOR persistence');

// ARP: per-layer HUMANIZE, per-pad ALTERNATE, exact UDK7 persistence.
e=await boot();run(900);for(let track=0;track<4;track++)e.web_ud_track_rx(track,track+1);
button(8);assert.equal(e.web_ud_ui_state(0),10);
assert.deepEqual([56,57,58].map(f=>get(0,0,0,f)),[0,25,0]);
e.web_enc(3,1);run(20);assert.equal(get(0,0,0,56),1);assert.equal(get(0,0,1,56),0);
e.web_enc(0,1);run(20);assert.equal(e.web_ud_ui_state(0),11);
assert.deepEqual([59,60,61,62].map(f=>get(0,0,0,f)),[100,100,100,100]);
e.web_enc(1,1);run(20);e.web_enc(4,-25);run(20);assert.equal(get(0,0,0,60),75);
assert.equal(get(0,0,1,60),75);button(8);assert.equal(e.web_ud_ui_state(0),10);button(8);assert.equal(e.web_ud_ui_state(0),11);
button(1);button(8);assert.equal(e.web_ud_ui_state(0),11,'ARP restores last page');
for(let l=0;l<2;l++){set(0,0,l,1,1);set(0,0,l,7,80);set(0,0,l,56,0);}
for(const [f,v] of [[59,100],[60,0],[61,0],[62,55]])set(0,0,0,f,v);
const strike=(note=36,vel=100)=>{e.web_ud_device_panic();run(4);e.web_ud_device_midi(1,0x90,note,vel);run(1);};
const hit=(l,f=0)=>e.web_ud_hit_state(0,0,l,f);
strike();assert.equal(hit(0),100);assert.equal(hit(1),-9999);
strike(37);strike();assert.equal(hit(0),-9999);assert.equal(hit(1),55);
strike();assert.equal(hit(0),100);
set(0,0,0,59,0);set(0,0,0,61,100);set(0,0,0,62,0);
strike();assert.equal(e.web_ud_track_busy(0),0);strike();assert.equal(hit(0),100,'silent hit advances');
for(const [f,v] of [[59,100],[60,100],[61,100],[62,100]])set(0,0,0,f,v);
set(0,0,1,1,0);set(0,0,0,5,0);set(0,0,0,6,0);set(0,0,0,8,0);set(0,0,0,48,0);
set(0,0,0,56,1);set(0,0,0,57,100);set(0,0,0,58,0);
const beforeTone=get(0,0,0,18),seen=[new Set(),new Set(),new Set(),new Set()];
for(let k=0;k<24;k++){strike();for(let f=1;f<=4;f++)seen[f-1].add(hit(0,f));assert.ok(hit(0,1)>=-16&&hit(0,1)<=16);assert.ok(hit(0,2)>=80&&hit(0,2)<=120);assert.ok(Math.abs(hit(0,4)-beforeTone)<=32);}
assert.ok(seen.every(s=>s.size>1),'all four dimensions vary');assert.equal(get(0,0,0,18),beforeTone);
set(0,0,0,58,1);for(let k=0;k<6;k++){strike();assert.equal(hit(0,2),100);assert.equal(hit(0,4),beforeTone);}
set(0,0,0,56,0);strike();assert.equal(hit(0,1),0);assert.equal(hit(0,2),100);assert.equal(hit(0,4),beforeTone);
e.web_ud_device_panic();run(20);
const fields7=[53,54,55,56,57,58,59,60,61,62,6,5,9,10,47,48,49,50,51,52];
const snap7=[];
for(let track=0;track<4;track++){
 for(let p=0;p<16;p++){
  for(let l=0;l<2;l++){
   for(const [f,v] of [[53,(p+l)&1],[54,(p+track)&1],[55,(p+l+track+1)&1],[56,(p+l)&1],[57,1+(p*7+l)%100],[58,(p+track+l)%5],[6,(p*3+l)%49-24],[5,(p*9+l)%129-64],[9,1+p],[10,127-p],[47,p&1],[48,p*7+l],[49,p%8],[50,(p+l)%10],[51,p*3+l],[52,p*7+l]])set(track,p,l,f,v);
  }
  for(let f=59;f<=62;f++)set(track,p,0,f,(p*9+f*7+track)%101);
  for(let l=0;l<2;l++)snap7.push(fields7.map(f=>get(track,p,l,f)));
 }
 assert.equal(e.web_ud_capture_track(track,track,0),0);
}
assert.equal(e.web_ud_capture_project(0,0),0);
function check7(){let q=0;for(let track=0;track<4;track++)for(let p=0;p<16;p++)for(let l=0;l<2;l++)assert.deepEqual(fields7.map(f=>get(track,p,l,f)),snap7[q++]);}
set(0,0,0,57,100);assert.equal(e.web_ud_project_recall(0,0),0);check7();
e.web_ud_device_store(1);run(200);assert.equal(e.web_ud_device_store_status(),2);
const arpFlash=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
e=await boot(arpFlash);check7();
console.log('PASS: ARP pages, alternate gain snapshots and silent rows, humanization ranges and targets, UDK7 project/NOR roundtrip');
