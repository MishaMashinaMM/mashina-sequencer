import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;e._initialize();e.web_nor_erase();e.web_boot();
assert.equal(e.web_ud_clock_preference(),320,'fresh DRUMS settings use 320 MHz');
e.web_master(700);
assert.notEqual(e.web_ud_track_set(0,0,0,2,19),0,'retired engine rejected');
// Existing single-kit integration tests address T1 on channel 1.
for(let t=0;t<4;t++)e.web_ud_track_rx(t,t?16:1);
function block(n=128){e.web_render(n);return [e.web_out_l(),e.web_out_r()].map(p=>Array.from(new Float32Array(e.memory.buffer,p,n)).reduce((a,v)=>a+Math.abs(v),0));}
function run(blocks=12){let sum=[0,0];for(let i=0;i<blocks;i++){let a=block();sum[0]+=a[0];sum[1]+=a[1];}return sum;}
run(900); // boot splash, beyond the key lock
for(const p of [0,1,2,3,4])for(const j of [0,1])for(const f of [12,13,14,15])e.web_ud_device_set(p,j,f,0);
for(const [p,j,f,v] of [[0,0,5,-64],[0,1,2,20],[0,1,5,64],[0,1,7,20],[0,1,1,1]])assert.equal(e.web_ud_device_set(p,j,f,v),0);
assert.ok(e.web_ud_device_midi(1,0x90,36,100));assert.ok(e.web_ud_device_midi(1,0x80,36,0));
let a=run(4);assert.ok(a[0]>0,'real mixer plays A');assert.ok(e.web_ud_device_source(1)===2,'one input creates two independent voices');
a=run(15);assert.ok(a[1]>0,'delayed B reaches output');
e.web_ud_device_panic();run(6);assert.equal(e.web_ud_device_busy(),0);
for(const [source,note] of [[1,37],[2,38],[3,39],[4,40]])assert.ok(e.web_ud_device_midi(source,0x90,note,100));
run(2);
for(let i=1;i<=4;i++)assert.equal(e.web_ud_device_source(i),1,'source '+i);
assert.ok(e.web_ud_device_midi(3,0,0,0));run(2);
assert.equal(e.web_ud_device_source(3),0);
for(const i of [1,2,4])assert.equal(e.web_ud_device_source(i),1);
assert.ok(e.web_ud_device_midi(2,0xb0,120,0));run(2);
assert.equal(e.web_ud_device_source(2),0);assert.equal(e.web_ud_device_source(4),1);
e.web_ud_device_panic();run(6);assert.equal(e.web_ud_device_busy(),0);
// Both layers independently reach all three shared processors.
for(const j of [0,1])for(const f of [12,13,14])e.web_ud_device_set(0,j,f,0);
e.web_ud_device_set(0,0,12,100);e.web_ud_device_set(0,1,13,100);e.web_ud_device_set(0,1,14,100);
e.web_ud_device_midi(1,0x90,36,120);
let fx=0;for(let i=0;i<4;i++){block();fx |= e.web_ud_device_fx_input();}
assert.equal(fx,1,'immediate A goes only to chorus');
fx=0;for(let i=0;i<18;i++){block();fx |= e.web_ud_device_fx_input();}
assert.equal(fx&6,6,'delayed B feeds both delay and reverb');
for(const f of [12,13,14])assert.equal(e.web_ud_device_get(1,0,f),0,'other pad remains dry');
e.web_ud_device_kit_save();const bytes=new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()).slice();
e.web_ud_device_set(0,0,12,0);
new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),bytes.length).set(bytes);
assert.equal(e.web_ud_device_kit_load(bytes.length),0);assert.equal(e.web_ud_device_get(0,0,12),100);
console.log('PASS: independent per-layer effect buses and integrated kit restore');
e.web_ud_device_panic();run(8);e.web_ud_device_cores(2);
for(let p=0;p<6;p++){e.web_ud_device_set(p,0,2,[10,15,20][p%3]);e.web_ud_device_set(p,0,3,0);e.web_ud_device_set(p,1,1,0);e.web_ud_device_midi(1,0x90,36+p,110);}
let split=0;for(let i=0;i<5;i++){block();split|=e.web_ud_device_core_mask();}
assert.ok(split,'integrated mixer schedules active synthesis on simulated second core');
assert.ok(e.web_ud_device_busy()>0);
e.web_ud_device_cores(1);run(3);assert.equal(e.web_ud_device_core_mask(),0);
console.log('PASS: integrated simulated dual-core synthesis and one-core fallback');
console.log('PASS: unified device mixer, MIDI note/release, USB/TRS/BLE1/BLE2 isolation, panic and FX sends');

// Panel input and persistent current-kit storage on actual emulated NOR.
e.web_ud_device_panic();run(100);
function button(n){e.web_buttons(1<<n);run(20);e.web_buttons(0);run(20);}
// GLO visual preview uses real panel encoders, not DOM overlays.
button(5); // GLO
assert.equal(e.web_ud_glo_state(0,0,0),0);
e.web_enc(2,1);run(20);assert.equal(e.web_ud_glo_state(1,0,0),0);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_glo_state(1,0,0),1);
let drawStart=e.web_screen_draws();
e.web_enc(4,-20);run(20);assert.equal(e.web_ud_glo_state(4,1,0),80);
assert.ok(e.web_screen_draws()-drawStart<=6,'GLO track level changes a row, not the screen');
assert.equal(e.web_ud_glo_state(4,0,0),100);
e.web_enc(0,1);run(20);assert.equal(e.web_ud_glo_state(0,0,0),1);
e.web_enc(2,2);run(20);assert.equal(e.web_ud_glo_state(2,0,0),2);
drawStart=e.web_screen_draws();
e.web_enc(3,-30);run(20);assert.equal(e.web_ud_glo_state(5,1,8),70);
assert.ok(e.web_screen_draws()-drawStart<=2,'GLO pad level changes one meter and one value');
assert.equal(e.web_ud_glo_state(5,1,0),100);
e.web_enc(1,1);run(20);assert.equal(e.web_ud_glo_state(1,0,0),2);assert.equal(e.web_ud_glo_state(2,0,0),2);
e.web_enc(2,10);run(20);assert.equal(e.web_ud_glo_state(1,0,0),2);assert.equal(e.web_ud_glo_state(2,0,0),3);
e.web_enc(1,-1);run(20);assert.equal(e.web_ud_glo_state(1,0,0),1);assert.equal(e.web_ud_glo_state(2,0,0),3);
e.web_enc(2,-1);run(20);assert.equal(e.web_ud_glo_state(2,0,0),2);
const screen=()=>new Uint16Array(e.memory.buffer,e.web_screen(),240*240).slice();
let last=screen();
for(let page=2;page<=6;page++){e.web_enc(0,1);run(20);assert.equal(e.web_ud_glo_state(0,0,0),page);assert.notDeepEqual(screen(),last);last=screen();}
e.web_enc(0,-6);run(20);e.web_enc(1,-3);run(20);e.web_enc(0,6);run(20);
button(1); // SEL / PAD MAP
button(5);assert.equal(e.web_ud_glo_state(0,0,0),6,'GLO remembers page');
button(1); // SEL / PAD MAP
console.log('PASS: seven GLO preview pages, four track selectors and sixteen-pad bank editing');
e.web_enc(2,2);run(20); // PRESETS pad 3
e.web_enc(1,1);run(20); // ALGO layer B
button(0); // FX
e.web_enc(3,35);run(20); // K1 chorus
e.web_enc(4,52);run(20); // K2 delay
assert.equal(e.web_ud_device_get(2,1,12),35);
assert.equal(e.web_ud_device_get(2,1,13),52);
assert.equal(e.web_ud_device_get(2,0,12),0);
e.web_ud_device_panic();run(100);
button(7); // SAVE
 e.web_enc(0,4);run(40); // TOOLS
button(10); // PLAY
run(100);
assert.equal(e.web_ud_device_store_status(),2,'saved via panel');
const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const first=nor.slice(0xcc000,0xd0000);
assert.ok(first.some(v=>v!==255));
e.web_ud_track_set(3,5,0,4,77);e.web_ud_track_rx(3,9);
e.web_ud_device_set(2,1,12,64);
// A confirmed SAVE must interrupt all voices, including queued note-ons.
e.web_ud_device_probe_hit(36,110);assert.ok(e.web_ud_device_busy()>0,'active before save');
e.web_ud_device_store(1);
assert.ok(e.web_ud_device_midi(1,0x90,36,110));
run(100);assert.equal(e.web_ud_device_busy(),0,'SAVE panics and suppresses pending notes');
assert.equal(e.web_ud_device_store_status(),2);
assert.ok(e.web_ud_device_midi(1,0x90,36,110));run(1);
assert.ok(e.web_ud_device_busy()>0,'new notes play after save');
e.web_ud_device_panic();run(6);
assert.ok(nor.slice(0xcc000,0xce000).some(v=>v!==255));
assert.ok(nor.slice(0xce000,0xd0000).some(v=>v!==255));
e.web_ud_device_set(2,1,12,0);
button(11); // REC on TOOLS = load
run(100);
assert.equal(e.web_ud_device_get(2,1,12),64);
assert.equal(e.web_ud_device_store_status(),3);
// Fresh instance must load the saved kit at cold boot.
const flash=nor.slice();
const {instance:boot}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const b=boot.exports;b._initialize();b.web_nor_erase();
new Uint8Array(b.memory.buffer,b.web_nor(),b.web_nor_size()).set(flash);
b.web_boot();assert.equal(b.web_ud_device_get(2,1,12),64);
assert.equal(b.web_ud_track_get(3,5,0,4),77);
assert.equal(b.web_ud_glo_state(3,3,0),9);
// Corrupt newest B payload: A remains readable.
flash[0xce000+256+20]^=1;
const {instance:recover}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const c=recover.exports;c._initialize();c.web_nor_erase();
new Uint8Array(c.memory.buffer,c.web_nor(),c.web_nor_size()).set(flash);
c.web_boot();assert.equal(c.web_ud_device_get(2,1,12),35);
console.log('PASS: physical panel FX controls, save/load, cold boot and corrupt-newest A/B fallback');

// Exercise the real governor against synthetic measured-load states.
// No elapsed WASM/host time is interpreted as hardware CPU capacity.
const {instance:poly}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const p=poly.exports;p._initialize();p.web_nor_erase();p.web_boot();
p.web_ud_track_rx(0,1);for(let t=1;t<4;t++)p.web_ud_track_rx(t,16);
p.web_ud_device_cores(2);
p.web_ud_probe_clear_voices();
assert.equal(p.web_ud_device_governor(0,24*8),16,'dual-core baseline');
assert.equal(p.web_ud_device_governor(0,172*20),16,'idle cannot earn capacity above baseline');
for(let i=0;i<16;i++)for(let j=0;j<2;j++){
  p.web_ud_device_set(i,j,2,15);p.web_ud_device_set(i,j,3,1); // dry LAB snare = four reference units
  p.web_ud_device_set(i,j,1,1);p.web_ud_device_set(i,j,12,0);
  p.web_ud_device_set(i,j,13,0);p.web_ud_device_set(i,j,14,0);p.web_ud_device_set(i,j,15,0);
}
assert.equal(p.web_ud_device_probe_hit(36,110),2);
assert.equal(p.web_ud_device_governor(1,1),16,'one expensive half must not reduce the cap');
assert.equal(p.web_ud_device_cost_limit(),64,'allocator cannot collapse to two active voices');
assert.equal(p.web_ud_device_actual_cap(),28,'physical pool stays distinct from the work budget');
assert.equal(p.web_ud_device_governor(3,12),16,'repeated guard pressure at two voices does not shrink admission cap');
assert.equal(p.web_ud_device_busy(),2);
for(let i=1;i<3;i++)p.web_ud_device_probe_hit(36+i,110);
assert.equal(p.web_ud_device_busy(),6);
assert.equal(p.web_ud_device_governor(3,1),16,'low-occupancy emergency preserves admission cap');
assert.equal(p.web_ud_device_busy(),4,'low-occupancy emergency still removes two actual voices');
p.web_ud_probe_clear_voices();
const afterEmergency=p.web_ud_device_budget_steals();
p.web_ud_device_probe_hit(36,110);
for(let i=1;i<8;i++)assert.equal(p.web_ud_device_probe_hit(36+i,110),2);
assert.equal(p.web_ud_device_busy(),16);
assert.equal(p.web_ud_device_budget_steals(),afterEmergency,'eight doubled pads fit the baseline');
assert.equal(p.web_ud_device_governor(2,2),16,'brief attack spike tolerated');
for(let cap=18;cap<=28;cap+=2){
  assert.equal(p.web_ud_device_governor(0,24),cap);
  p.web_ud_device_probe_hit(36+(cap/2-1),115);
  assert.equal(p.web_ud_device_busy(),cap);
}
assert.equal(p.web_ud_device_budget_steals(),afterEmergency,'28 layers fit after measured headroom');
assert.equal(p.web_ud_device_governor(2,8),27,'sustained hot load reduces cap');
assert.equal(p.web_ud_device_busy(),27);
assert.equal(p.web_ud_device_governor(3,1),25,'overload guard cuts actual work immediately');
assert.equal(p.web_ud_device_busy(),25);
assert.equal(p.web_ud_device_governor(0,24),27,'headroom recovers capacity');
p.web_ud_device_cores(1);p.web_ud_probe_clear_voices();
assert.equal(p.web_ud_device_governor(0,24),8,'one-core ceiling');
assert.equal(p.web_ud_device_governor(2,100),8,'idle FX pressure must not ratchet down the voice cap');
assert.equal(p.web_ud_device_probe_hit(36,110),2);
assert.equal(p.web_ud_device_governor(1,1),8);
assert.equal(p.web_ud_device_actual_cap(),8);
assert.equal(p.web_ud_device_probe_hit(37,110),2);
assert.equal(p.web_ud_device_busy(),4,'two doubled pads never lose voices merely because of a prior soft spike');
p.web_ud_device_cores(2);p.web_ud_probe_clear_voices();
assert.equal(p.web_ud_device_governor(0,24*4),16,'dual core baseline recovery from silence');
assert.equal(p.web_ud_device_governor(0,172*20),16,'idle cannot qualify higher capacity');
console.log('PASS: measured headroom to 28 voices, no occupancy clamp, transient attack tolerance, immediate emergency shed and core fallback');

// The historical peak survives idle and later lower-cost halves. A second
// snapshot independently retains low-occupancy timing (<=6 voices).
p.web_ud_peak_probe(100,12,10);
p.web_ud_peak_probe(90,4,30);
p.web_ud_peak_probe(80,2,40);
assert.deepEqual([0,1,2].map(i=>p.web_ud_peak_read(0,i)),[100,12,10]);
assert.deepEqual([0,1,2].map(i=>p.web_ud_peak_read(1,i)),[90,4,30]);
p.web_ud_peak_probe(110,6,50);
assert.deepEqual([0,1,2].map(i=>p.web_ud_peak_read(0,i)),[110,6,50]);
assert.deepEqual([0,1,2].map(i=>p.web_ud_peak_read(1,i)),[110,6,50]);
console.log('PASS: retained peak half and low-occupancy timing snapshots');

// Four independent tracks share the same governor and voice pool.
for(let t=0;t<4;t++){e.web_ud_track_rx(t,t+1);e.web_ud_track_set(t,0,0,0,60);e.web_ud_track_set(t,0,1,1,0);}
e.web_ud_device_panic();run(100);
for(let t=0;t<4;t++)e.web_ud_device_midi(1,0x90+t,60,120);
run(1);
for(let t=0;t<4;t++)assert.equal(e.web_ud_track_busy(t),1,'track '+t+' routes independently');
e.web_ud_track_set(2,0,0,4,73);
assert.equal(e.web_ud_track_get(2,0,0,4),73);
assert.notEqual(e.web_ud_track_get(0,0,0,4),73);
e.web_ud_device_panic();run(100);
for(let t=0;t<4;t++)e.web_ud_track_rx(t,1);
e.web_ud_device_midi(1,0x90,60,120);run(1);
for(let t=0;t<4;t++)assert.equal(e.web_ud_track_busy(t),1,'shared MIDI channel layers tracks');
console.log('PASS: four independent kits, separate MIDI routing and shared-channel layering');

// Test the new SAVE panel modes without relying on direct library writes.
const {instance:storage}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const z=storage.exports;z._initialize();z.web_nor_erase();z.web_boot();
function zrun(n=20){for(let i=0;i<n;i++)z.web_render(128);}
function zbutton(n){z.web_buttons(1<<n);zrun();z.web_buttons(0);zrun();}
function zknob(n,d){z.web_enc(n,d);zrun();}
zrun(900);zbutton(7);zrun(200); // SAVE > SOUND > USER
for(let t=0;t<4;t++){
 z.web_ud_track_set(t,0,0,12,50+t);
 if(t){zknob(1,1);zknob(3,1);} // ALGO track, K1 slot
 zbutton(10); // open NAME
 if(t===0){
   const pix=(x,y)=>new Uint16Array(z.memory.buffer,z.web_screen(),240*240)[y*240+x];
   assert.equal(pix(120,73),65535,'modal thin white top edge');
   assert.equal(pix(120,201),65535,'modal thin white bottom edge');
   assert.equal(pix(4,104),65535,'modal white side');
   assert.equal(pix(5,104),0,'one pixel border and black interior');
   assert.notEqual(pix(4,73),65535,'rounded corner');
   let start=z.web_screen_draws();zrun(80);
   assert.equal(z.web_screen_draws()-start,0,'SAVE name modal is idle when no encoder moves');
   zknob(0,1);assert.ok(z.web_screen_draws()-start<=2,'cursor updates only two character cells');
   zknob(0,-1);
   // A blank at the end of USER 001 wraps backwards to colon.
   zknob(0,8);
   assert.equal(z.web_ud_name_char(8),32);
   zknob(3,-1);assert.equal(z.web_ud_name_char(8),58);
   zknob(3,1);assert.equal(z.web_ud_name_char(8),32);
   zknob(2,-2);assert.equal(z.web_ud_name_char(8),95);
   zknob(4,3);assert.equal(z.web_ud_name_char(8),65);
   zknob(5,-1);assert.equal(z.web_ud_name_char(8),32);
   zknob(6,-1);assert.equal(z.web_ud_name_char(8),58);
   zknob(6,1);assert.equal(z.web_ud_name_char(8),32);
   zknob(0,-8);
   console.log('PASS: circular SAVE character selection via PRESET and K1-K4');
 }
 zbutton(10);zrun(200);assert.equal(z.web_ud_device_store_status(),2,'panel kit save T'+(t+1));
 assert.equal(z.web_ud_track_ref(t),t+1);
 if(t===0){
   const before=new Uint16Array(z.memory.buffer,z.web_screen(),240*240).slice();
   zbutton(10); // occupied slot -> overwrite confirmation
   const pix=(x,y)=>new Uint16Array(z.memory.buffer,z.web_screen(),240*240)[y*240+x];
   assert.equal(pix(120,78),65535,'confirmation white border');
   assert.equal(pix(15,105),0,'confirmation black interior');
   assert.equal(pix(14,78),before[78*240+14],'outside rounded corner preserved');
   zbutton(12); // cancel
   assert.equal(pix(120,78),before[78*240+120],'cancel restores underlying grid');
 }
}
zbutton(5);zknob(0,-6);zknob(1,-3);zknob(4,-23);zknob(0,2);zknob(3,5);zknob(4,7);
zbutton(7);zknob(0,2);zrun(200); // SECTIONS
zbutton(10);zbutton(10);zrun(200);assert.equal(z.web_ud_device_store_status(),2,'panel project save');
// Create a distinct stored section using the same four kits in reverse order.
assert.equal(z.web_ud_project_read(0,0),0);
const sec=new Uint8Array(z.memory.buffer,z.web_ud_project_entry(),152);
sec.set([3,2,1,0],1);
sec.fill(0,8,24);sec.set(new TextEncoder().encode("REVERSED"),8);
assert.equal(z.web_ud_project_write(0,1),0);zrun(200);
const preview=()=>Array.from({length:4},(_,t)=>z.web_ud_section_preview_ref(t));
const live=()=>Array.from({length:4},(_,t)=>z.web_ud_track_ref(t));
function previewName(t){
 const p=z.web_ud_section_preview_name(t),a=new Uint8Array(z.memory.buffer,p,17);
 return new TextDecoder().decode(a.subarray(0,a.indexOf(0)>=0?a.indexOf(0):a.length));
}
assert.deepEqual(preview(),[1,2,3,4]);
assert.equal(previewName(0),"USER 001");
zknob(3,1);assert.deepEqual(preview(),[4,3,2,1]);assert.equal(previewName(0),"USER 004");
assert.deepEqual(live(),[1,2,3,4],"browse must not recall");
zknob(3,1);assert.deepEqual(preview(),[0,0,0,0]);assert.equal(previewName(0),"--");
assert.deepEqual(live(),[1,2,3,4]);
zknob(3,-2);assert.deepEqual(preview(),[1,2,3,4]);
for(let t=0;t<4;t++)z.web_ud_track_set(t,0,0,12,0);
zbutton(11);zrun(100);assert.equal(z.web_ud_device_store_status(),3,'panel project recall');
for(let t=0;t<4;t++){assert.equal(z.web_ud_track_get(t,0,0,12),50+t);assert.equal(z.web_ud_track_ref(t),t+1);}
zknob(0,2);zbutton(10);zrun(100);assert.equal(z.web_ud_device_store_status(),2);
const image=new Uint8Array(z.memory.buffer,z.web_nor(),z.web_nor_size()).slice();
const {instance:stored}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const y=stored.exports;y._initialize();y.web_nor_erase();new Uint8Array(y.memory.buffer,y.web_nor(),y.web_nor_size()).set(image);y.web_boot();
for(let t=0;t<4;t++){assert.equal(y.web_ud_track_get(t,0,0,12),50+t);assert.equal(y.web_ud_track_ref(t),t+1);}
console.log('PASS: MASHINA-style SAVE panel USER, SECTIONS and TOOLS operations and persistent associations');

// ENV PERFORMANCE data: pad-wide routing and retrigger, layer-specific timbre.
for(const [f,v] of [[45,3],[46,2],[47,1],[48,91]])assert.equal(e.web_ud_track_set(0,0,0,f,v),0);
assert.equal(e.web_ud_track_get(0,0,1,45),3);
assert.equal(e.web_ud_track_get(0,0,1,46),2);
assert.equal(e.web_ud_track_get(0,0,1,47),1);
assert.equal(e.web_ud_track_get(0,0,1,48),0);
e.web_ud_track_set(0,0,1,48,37);
e.web_ud_device_kit_save();const perfBytes=new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()).slice();
assert.equal(new TextDecoder().decode(perfBytes.subarray(0,4)),'UDK4');
assert.equal(perfBytes.length,1164);
for(const l of [0,1])e.web_ud_track_set(0,0,l,48,0);
e.web_ud_track_set(0,0,0,47,0);
new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),perfBytes.length).set(perfBytes);
assert.equal(e.web_ud_device_kit_load(perfBytes.length),0);
assert.equal(e.web_ud_track_get(0,0,1,47),1);
assert.equal(e.web_ud_track_get(0,0,0,48),91);
assert.equal(e.web_ud_track_get(0,0,1,48),37);
// Repeated note with two layers must replace old attacks without choking the new siblings.
e.web_ud_device_panic();run(10);e.web_ud_track_rx(0,1);
for(let track=1;track<4;track++)e.web_ud_track_rx(track,16);
for(const [f,v] of [[45,0],[46,0],[47,1]])e.web_ud_track_set(0,0,0,f,v);
for(let l=0;l<2;l++){e.web_ud_track_set(0,0,l,1,1);e.web_ud_track_set(0,0,l,4,100);e.web_ud_track_set(0,0,l,7,80);}
e.web_ud_device_midi(1,0x90,60,100);run(1);
assert.equal(e.web_ud_track_busy(0),2);
e.web_ud_device_midi(1,0x90,60,100);run(1);
assert.equal(e.web_ud_track_busy(0),2,'restart cancels both pending layers');
e.web_ud_track_set(0,0,0,47,0);
e.web_ud_device_midi(1,0x90,60,100);run(1);
assert.equal(e.web_ud_track_busy(0),4,'overlap retains previous pending layers');
console.log('PASS: pad performance scope, UDK4 roundtrip and restart/overlap');

assert.equal(y.web_ud_restore_enabled(),1);
assert.equal(y.web_ud_sleep(),0);y.web_ud_sleep_set(4);assert.equal(y.web_ud_sleep(),0);
y.web_ud_clock_preference_set(360);
y.web_ud_restore_set(0);for(let i=0;i<900;i++)y.web_render(128);
const offImage=new Uint8Array(y.memory.buffer,y.web_nor(),y.web_nor_size()).slice();
const {instance:offBoot}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const off=offBoot.exports;off._initialize();off.web_nor_erase();new Uint8Array(off.memory.buffer,off.web_nor(),off.web_nor_size()).set(offImage);off.web_boot();
assert.equal(off.web_ud_restore_enabled(),0);
assert.equal(off.web_ud_clock_preference(),360,'explicit clock preference survives restart');
assert.equal(off.web_ud_track_ref(0),0);
off.web_ud_device_store(2);for(let i=0;i<900;i++)off.web_render(128);
assert.equal(off.web_ud_track_get(0,0,0,12),50);
assert.equal(off.web_ud_track_ref(0),1);
console.log('PASS: RESTORE LAST OFF persists, manual LOAD ALL still restores snapshot, sleep fixed NEVER');

/* LOAD, FX and last-performance regressions on real emulated storage. */
const {instance:recallInstance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const recall=recallInstance.exports;recall._initialize();recall.web_nor_erase();recall.web_boot();
const rr=(n)=>{for(let i=0;i<n;i++)recall.web_render(128);};
rr(900);
recall.web_ud_track_rx(0,1);
for(let t=1;t<4;t++)recall.web_ud_track_rx(t,16);
assert.equal(recall.web_ud_track_set(0,0,0,2,20),0);
assert.equal(recall.web_ud_track_set(0,0,0,3,2),0);
assert.equal(recall.web_ud_track_set(0,0,0,1,1),0);
assert.equal(recall.web_ud_capture_track(0,0,0),0);
recall.web_ud_fx_set_test(1,0,23);
recall.web_ud_fx_set_test(2,1,51);
recall.web_ud_fx_set_test(5,0,2);
recall.web_ud_fx_set_test(5,3,-9);
recall.web_ud_fx_set_test(7,1,82);
const fxControls=[[1,0],[2,1],[5,0],[5,3],[7,1]];
const fxValues=()=>fxControls.map(([p,k])=>recall.web_ud_fx_value(p,k));
const expectedFx=fxValues();
assert.deepEqual(expectedFx,[23,51,2,-9,82]);
const eqValues=()=>[0,1,2,3].map(k=>recall.web_ud_eq_test(k,-999));
for(const [k,v] of [[0,9],[1,-15],[2,15],[3,0]])recall.web_ud_eq_test(k,v);
assert.equal(recall.web_ud_capture_project(0,0),0);
for(const [k,v] of [[0,-2],[1,3],[2,0],[3,1]])recall.web_ud_eq_test(k,v);
recall.web_ud_fx_set_test(1,0,0);recall.web_ud_fx_set_test(2,1,10);
recall.web_ud_fx_set_test(5,0,0);recall.web_ud_fx_set_test(7,1,0);
assert.equal(recall.web_ud_project_recall(0,0),0);
assert.deepEqual(fxValues(),expectedFx,'section roundtrip global distortion, delay, reverb model/AIR, chorus');
assert.deepEqual(eqValues(),[9,-15,15,0],'section restores EQ gains and bypass');
recall.web_ud_track_rx(0,1);
recall.web_ud_device_probe_hit(36,110);assert.ok(recall.web_ud_device_busy()>0,'active before kit recall');
recall.web_ud_device_store(4);rr(80);
assert.equal(recall.web_ud_device_store_status(),3,'confirmed preset LOAD does not wait for decay');
assert.equal(recall.web_ud_device_busy(),0);
recall.web_ud_device_probe_hit(36,110);assert.ok(recall.web_ud_device_busy()>0,'playing resumes after recall');
recall.web_ud_device_store(6);rr(80);
assert.equal(recall.web_ud_device_store_status(),3,'confirmed section LOAD');
assert.equal(recall.web_ud_device_busy(),0);
recall.web_ud_eq_test(0,5);recall.web_ud_eq_test(1,-4);recall.web_ud_eq_test(2,3);recall.web_ud_eq_test(3,1);
recall.web_ud_track_set(0,0,0,4,77);
const beforeAuto=new Uint8Array(recall.memory.buffer,recall.web_nor(),recall.web_nor_size()).slice();
rr(4600); // ~13 s of idle; enough for a stable performance checkpoint
const autoImage=new Uint8Array(recall.memory.buffer,recall.web_nor(),recall.web_nor_size()).slice();
assert.notDeepEqual(autoImage.slice(0xcc000,0xd0000),beforeAuto.slice(0xcc000,0xd0000),'idle checkpoint written');
assert.deepEqual(autoImage.slice(0xa0000,0xcc000),beforeAuto.slice(0xa0000,0xcc000),'automatic checkpoint never edits kits');
const {instance:autoBoot}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const restored=autoBoot.exports;restored._initialize();restored.web_nor_erase();
new Uint8Array(restored.memory.buffer,restored.web_nor(),restored.web_nor_size()).set(autoImage);
restored.web_boot();
assert.equal(restored.web_ud_track_get(0,0,0,4),77);
assert.deepEqual(fxControls.map(([p,k])=>restored.web_ud_fx_value(p,k)),expectedFx);
assert.deepEqual([0,1,2,3].map(k=>restored.web_ud_eq_test(k,-999)),[5,-4,3,1]);
console.log('PASS: immediate LOAD, global section FX and idle full-performance restoration');

/* Verify that confirmed erases behave like SAVE/LOAD and retain all
 * reference protections. Test with sustained notes and queued new hits. */
assert.equal(restored.web_ud_project_recall(0,0),0);
assert.deepEqual([0,1,2,3].map(k=>restored.web_ud_eq_test(k,-999)),[9,-15,15,0]);
const er=(n)=>{for(let i=0;i<n;i++)restored.web_render(128);};
er(900);
function eraseWhilePlaying(op,status){
 restored.web_ud_device_probe_hit(36,110);
 assert.ok(restored.web_ud_device_busy()>0,'active before erase '+op);
 restored.web_ud_device_store(op);
 restored.web_ud_device_midi(1,0x90,36,110);
 er(80);
 assert.equal(restored.web_ud_device_store_status(),status,'erase result '+op);
 assert.equal(restored.web_ud_device_busy(),0,'erase stops drum voices '+op);
}
// Cannot delete a referenced kit, even after silencing the audio.
eraseWhilePlaying(7,11);
assert.equal(restored.web_ud_library_read(0),0);
eraseWhilePlaying(8,2);
assert.equal(restored.web_ud_project_read(0,0),3);
// Create two sections, then clear the whole project, not its USER kit.
assert.equal(restored.web_ud_capture_project(0,0),0);
assert.equal(restored.web_ud_capture_project(0,1),0);
eraseWhilePlaying(9,2);
assert.equal(restored.web_ud_project_read(0,0),3);
assert.equal(restored.web_ud_project_read(0,1),3);
assert.equal(restored.web_ud_library_read(0),0);
eraseWhilePlaying(7,2);
assert.equal(restored.web_ud_library_read(0),3);
restored.web_ud_device_probe_hit(36,110);
assert.ok(restored.web_ud_device_busy()>0,'normal playing resumes after erase');
console.log('PASS: confirmed USER erase, section clear and whole project clear panic immediately; references protected');

/* Device-wide audio mode is selected with HOME K2, not a project field. */
const {instance:audioInstance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const ao=audioInstance.exports;ao._initialize();ao.web_nor_erase();ao.web_boot();
function arun(n=20){for(let i=0;i<n;i++)ao.web_render(128);}
function abutton(n){ao.web_buttons(1<<n);arun();ao.web_buttons(0);arun();}
arun(900);
assert.equal(ao.web_ud_audio_out(),0,'default stereo');
assert.equal(ao.web_ud_led_setting(),0,'fixed HIGH');
for(const [l,r,w] of [[32767,32767,32767],[-32768,-32768,-32768],[32767,-32768,0],[32767,0,16383],[0,-32768,-16384],[123,-123,0]])
 assert.equal(ao.web_ud_mono_sample(l,r),w);
ao.web_ud_track_rx(0,1);for(let t=1;t<4;t++)ao.web_ud_track_rx(t,16);
ao.web_ud_track_set(0,0,0,1,1);ao.web_ud_track_set(0,0,1,1,0);ao.web_ud_track_set(0,0,0,5,-64);
for(const f of [12,13,14,15])ao.web_ud_track_set(0,0,0,f,0);
function checkAudio(mono){
 ao.web_ud_device_probe_hit(36,120);
 let energy=0,difference=0;
 for(let b=0;b<20;b++){
  ao.web_render(128);
  const l=new Float32Array(ao.memory.buffer,ao.web_out_l(),128),r=new Float32Array(ao.memory.buffer,ao.web_out_r(),128);
  for(let i=0;i<128;i++){energy+=Math.abs(l[i])+Math.abs(r[i]);difference+=Math.abs(l[i]-r[i]);}
 }
 assert.ok(energy>0,'audible output');
 if(mono)assert.equal(difference,0,'identical analog output samples');
 else assert.ok(difference>0,'stereo panning preserved');
 ao.web_ud_device_panic();arun(100);
}
checkAudio(false);
abutton(6);ao.web_enc(4,1);arun();assert.equal(ao.web_ud_audio_out(),1,'HOME K2 MONO');
abutton(6);arun(900);checkAudio(true);
const audioImage=new Uint8Array(ao.memory.buffer,ao.web_nor(),ao.web_nor_size()).slice();
const {instance:audioReboot}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const ab=audioReboot.exports;ab._initialize();ab.web_nor_erase();
new Uint8Array(ab.memory.buffer,ab.web_nor(),ab.web_nor_size()).set(audioImage);ab.web_boot();
assert.equal(ab.web_ud_audio_out(),1,'mono persists across cold boot');
assert.equal(ab.web_ud_led_setting(),0);
abutton(6);ao.web_enc(4,-1);arun();assert.equal(ao.web_ud_audio_out(),0,'HOME K2 STEREO');
abutton(6);arun(100);checkAudio(false);
console.log('PASS: HOME AUDIO OUT, exact safe average, stereo/mono rendering, persistent global mode');

/* Exercise physical encoder timing through the actual UI, not a fake
 * direct parameter increment. Slow detents and OFF stay linear. */
const {instance:speedInstance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const sp=speedInstance.exports;sp._initialize();sp.web_nor_erase();sp.web_boot();
function sr(n=20){for(let i=0;i<n;i++)sp.web_render(128);}
function sb(n){sp.web_buttons(1<<n);sr();sp.web_buttons(0);sr();}
function sk(role,d,n=20){sp.web_enc(role,d);sr(n);}
function burst(role,d,n=5){sr(40);for(let i=0;i<n;i++)sk(role,d,3);}
sr(900);assert.equal(sp.web_ud_speedup(),1);
sb(5);sk(0,3);assert.equal(sp.web_ud_glo_state(0,0,0),3);
sk(3,50);sr(40);
let startSend=sp.web_ud_glo_state(7,0,0);
assert.ok(startSend>=50,'seed GLO SENDS away from lower bound');
burst(3,-1);let fastDrop=startSend-sp.web_ud_glo_state(7,0,0);
assert.ok(fastDrop>5,'GLO SENDS accelerated: '+fastDrop);
sb(6);sk(0,-9);sk(6,-1);assert.equal(sp.web_ud_speedup(),0);
sb(6);let offSend=sp.web_ud_glo_state(7,0,0);burst(3,1);
assert.equal(sp.web_ud_glo_state(7,0,0)-offSend,5,'OFF is one step per detent');
sb(6);sk(6,1);assert.equal(sp.web_ud_speedup(),1);sb(6);
let slowSend=sp.web_ud_glo_state(7,0,0);for(let i=0;i<3;i++)sk(3,-1,40);
assert.equal(slowSend-sp.web_ud_glo_state(7,0,0),3,'slow remains precise');
sb(0);sk(0,-8);sp.web_ud_track_set(0,0,0,12,20);
burst(3,1);assert.ok(sp.web_ud_track_get(0,0,0,12)>25,'PAD FX acceleration');
sb(2);sk(0,-3);sp.web_ud_track_set(0,0,0,4,40);
burst(4,1);assert.ok(sp.web_ud_track_get(0,0,0,4)>45,'ENV level acceleration');
sb(4);sk(0,-9);sp.web_ud_track_set(0,0,0,16,40);
burst(3,1);assert.ok(sp.web_ud_track_get(0,0,0,16)>45,'EDIT acceleration');
sb(1);sp.web_ud_track_set(0,0,0,0,36);burst(3,1);
assert.ok(sp.web_ud_track_get(0,0,0,0)>41,'SEL note acceleration');
let before=sp.web_ud_track_get(0,0,0,11);sk(4,before?-1:1,3);
assert.equal(sp.web_ud_track_get(0,0,0,11),before?0:1,'binary option precise');
console.log('PASS: KNOB SPEEDUP default ON, HOME toggle, fast/slow detents, GLO SENDS, PAD FX, ENV, EDIT, SEL');
