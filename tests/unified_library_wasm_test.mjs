/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
const OK=0,INVALID=1,EMPTY=3,REFERENCED=4,FOREIGN=5;
async function boot(flash){
 const {instance}=await WebAssembly.instantiate(wasm,{}), e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(flash)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(flash);
 e.web_boot();return e;
}
const e=await boot();
const nor=e=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const entry=e=>new Uint8Array(e.memory.buffer,e.web_ud_library_entry(),e.web_ud_library_entry_size());
const project=e=>new Uint8Array(e.memory.buffer,e.web_ud_project_entry(),380);
const name=(r,s)=>r.set(new TextEncoder().encode(s),4);
function kit(e,slot,fx){
 e.web_ud_device_set(0,0,12,fx);
 e.web_ud_device_set(0,1,1,1);
 e.web_ud_device_set(0,1,5,slot%65-32);
 e.web_ud_device_kit_save();
 const wire=new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size());
 const r=entry(e);r.fill(0);r[0]=1;name(r,"KIT "+(slot+1));r.set(wire,20);
 return r.slice();
}
function ref(e,slot,s){
 const r=project(e);r.fill(0);r[0]=1;r.fill(slot,1,5);r.set(new TextEncoder().encode(s),8);for(let t=0;t<4;t++)r[24+t*32+1]=100;
}
assert.equal(e.web_ud_library_slots(),32);
assert.equal(e.web_ud_library_user_slots(),16);
assert.equal(e.web_ud_library_entry_size(),1184);
const before=nor(e).slice();
for(let i=0;i<16;i++)assert.equal(e.web_ud_library_read(i),EMPTY);
const factoryNames=["X ORIGINAL","LAB ORIGINAL","LAB ORGANIC","IND ORIGINAL","808 ORIGINAL","909 ORIGINAL","X DELUXE","LAB DELUXE","LAB ORGANIC 2","IND DELUXE","808 DELUXE","909 DELUXE","ORGANIC","MACHINE","ANALOG","METALLIC","MINIMAL","COLOSSAL","TECHNO","HIP HOP","POST PUNK","INDUSTRIAL","ELECTRO","ROCK","VELOCITY","ALTERNATE","MOTION","HUMAN","TUNED","AMBIENT","GLITCH","MASHINA"];
const hasClassic=e.web_ud_classic_enabled();
for(let i=0;i<16;i++){
 assert.equal(e.web_ud_library_read(i+16),hasClassic?OK:EMPTY);
 if(!hasClassic)continue;
 const record=entry(e).slice();
 assert.equal(new TextDecoder().decode(record.slice(4,20)).replace(/\0.*$/,''),factoryNames[i]);
 assert.equal(e.web_ud_library_recall(i+16),OK);
 let a=0,b=0,models=new Set(),kinds=new Set();
 for(let p=0;p<16;p++){
  assert.equal(e.web_ud_device_get(p,0,0),36+p);
  assert.equal(e.web_ud_device_get(p,0,11),1);
  a+=e.web_ud_device_get(p,0,1);b+=e.web_ud_device_get(p,1,1);
  assert.notEqual(e.web_ud_device_get(p,0,2),19);assert.notEqual(e.web_ud_device_get(p,1,2),19);models.add(e.web_ud_device_get(p,0,2));kinds.add(e.web_ud_device_get(p,0,3));
  if(i===24){assert.equal(e.web_ud_device_get(p,0,10),79);assert.equal(e.web_ud_device_get(p,1,9),80);}
  if(i===25){assert.equal(e.web_ud_device_get(p,0,60),0);assert.equal(e.web_ud_device_get(p,0,61),0);}
  if(i===26)assert.ok(e.web_ud_device_get(p,0,52)>0);
  if(i===27)assert.equal(e.web_ud_device_get(p,0,56),1);
 }
 assert.equal(a,16);assert.equal(b,i<6?0:i<12?5:i<18?0:i<26?16:i===31?7:0);
 if(i<6){assert.equal(models.size,1);assert.equal(kinds.size,[8,10,8,12,16,16][i]);}
 if(i>=12&&i<18)assert.equal(models.size,5);
 e.web_ud_device_kit_save();
 assert.deepEqual(new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()),record.slice(20));
 // Isolate each enabled layer through the actual synthesis path, with
 // the supplied patch, pitch, velocity limits, offsets and modulation.
 // This is a signal sanity check, not subjective acoustic approval.
 for(let p=0;p<16;p++)for(let j=0;j<2;j++){
  if(!e.web_ud_device_get(p,j,1))continue;
  e.web_ud_init();
  new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()).set(record.slice(20));
  assert.equal(e.web_ud_kit_load(e.web_ud_kit_size()),0);
  assert.equal(e.web_ud_set(p,j^1,1,0),0);
  // Alternate layers can be silent on the first hit by design; audition
  // the enabled hit directly in the isolated fixture, without changing
  // the actual factory record.
  if(i===25){assert.equal(e.web_ud_set(p,j,59+j,100),0);assert.equal(e.web_ud_set(p,j,61+j,100),0);}
  assert.equal(e.web_ud_hit_pad(p,i===24&&j===0?60:110),1,'factory trigger '+i+'/'+p+'/'+j);
  let peak=0;
  for(let block=0;block<6;block++){
   e.web_ud_render(1024);
   for(const ch of [e.web_out_l(),e.web_out_r()])for(const v of new Float32Array(e.memory.buffer,ch,1024)){
    assert.ok(Number.isFinite(v));peak=Math.max(peak,Math.abs(v));
   }
  }
  assert.ok(peak>0.00001,'silent factory layer '+i+'/'+p+'/'+j);
 }

}
assert.deepEqual(nor(e),before,'factory reads and recalls do not write flash');
if(hasClassic){
 assert.equal(e.web_ud_library_recall(16),OK);
 assert.equal(e.web_ud_track_set(0,0,0,4,77),0);
 assert.equal(e.web_ud_capture_track(0,0,0),OK);
 assert.equal(e.web_ud_library_recall(0),OK);assert.equal(e.web_ud_device_get(0,0,4),77);
 assert.equal(e.web_ud_library_recall(16),OK);assert.notEqual(e.web_ud_device_get(0,0,4),77);
 entry(e).fill(0);assert.equal(e.web_ud_library_write(0,0),OK);
}
console.log('PASS: 16 factory kits with exact saved records, engine coverage, layer counts, performance features and USER edit/copy');
for(let p=0;p<8;p++)for(let s=0;s<4;s++)assert.equal(e.web_ud_project_read(p,s),EMPTY);
const saved=[];
for(let i=0;i<32;i++){
 saved[i]=kit(e,i,i);
 assert.equal(e.web_ud_library_write(i,0),OK,'save '+i);
}
for(let i=0;i<32;i++){
 assert.equal(e.web_ud_library_read(i),OK);
 assert.deepEqual(entry(e),saved[i],'bank neighbors preserved '+i);
}
assert.equal(e.web_ud_library_read(32),INVALID);
for(let p=0;p<8;p++)for(let s=0;s<4;s++){
 const slot=p*4+s;
 ref(e,slot,'P'+(p+1)+':'+String.fromCharCode(65+s));
 assert.equal(e.web_ud_project_write(p,s),OK);
}
for(let p=0;p<8;p++)for(let s=0;s<4;s++){
 assert.equal(e.web_ud_project_read(p,s),OK);
 assert.equal(project(e)[1],p*4+s);
 assert.equal(e.web_ud_project_recall(p,s),OK);
 assert.equal(e.web_ud_device_get(0,0,12),p*4+s);
}
console.log('PASS: all 32 named complete kits, all eight projects A-D, independent records and recall');
assert.equal(e.web_ud_library_refs(0),1);
assert.equal(e.web_ud_library_refs(31)>>>0,0x80000000);
const replacement=kit(e,0,97),pre=nor(e).slice();
assert.equal(e.web_ud_library_write(0,0),REFERENCED);
assert.deepEqual(nor(e),pre,'blocked overwrite performs no writes');
assert.equal(e.web_ud_library_write(0,1),OK);
assert.equal(e.web_ud_project_recall(0,0),OK);
assert.equal(e.web_ud_device_get(0,0,12),97);
entry(e).fill(0);
assert.equal(e.web_ud_library_write(0,1),REFERENCED,'cannot delete referenced kit');
assert.equal(e.web_ud_library_read(0),OK);assert.deepEqual(entry(e),replacement);
project(e).fill(0);assert.equal(e.web_ud_project_write(3,3),OK);
entry(e).fill(0);assert.equal(e.web_ud_library_write(15,0),OK);
ref(e,15,'EMPTY TARGET');assert.equal(e.web_ud_project_write(0,0),EMPTY);
project(e).fill(0);assert.equal(e.web_ud_project_write(0,0),OK);
entry(e).fill(0);assert.equal(e.web_ud_library_write(0,0),OK);
assert.equal(e.web_ud_library_read(0),EMPTY);
assert.equal(e.web_ud_project_read(0,0),EMPTY);
console.log('PASS: protected references, explicitly authorized replacement propagates, deletion requires unreference, empty target rejected');
assert.deepEqual(nor(e).slice(0,0xa0000),before.slice(0,0xa0000));
assert.deepEqual(nor(e).slice(0xb6000,0xd0000),before.slice(0xb6000,0xd0000),'reserved bank untouched');
assert.deepEqual(nor(e).slice(0xda000),before.slice(0xda000),'current kit, settings and remaining flash untouched');
const flash=nor(e).slice();
const cold=await boot(flash);
assert.equal(cold.web_ud_library_read(30),OK);assert.deepEqual(entry(cold),saved[30]);
assert.equal(cold.web_ud_project_recall(7,3),OK);assert.equal(cold.web_ud_device_get(0,0,12),31);
console.log('PASS: cold-boot storage persistence and exact flash reservation');
// Isolate a bank with two commits. A remains valid when newer B is torn.
const f=await boot();
const old=kit(f,0,11);assert.equal(f.web_ud_library_write(0,0),OK);
kit(f,0,22);assert.equal(f.web_ud_library_write(0,0),OK);
const broken=nor(f).slice();
broken[0xa1000+256+99]^=1;
const recovered=await boot(broken);
assert.equal(recovered.web_ud_library_read(0),OK);assert.deepEqual(entry(recovered),old);
kit(recovered,0,33);assert.equal(recovered.web_ud_library_write(0,0),OK);
assert.equal(recovered.web_ud_library_recall(0),OK);assert.equal(recovered.web_ud_device_get(0,0,12),33);
// First use must not erase unknown or partially written sectors.
const foreign=await boot();nor(foreign)[0xa0000+1024]=0x77;
kit(foreign,0,44);
const snap=nor(foreign).slice();
assert.equal(foreign.web_ud_library_write(0,0),FOREIGN);
assert.deepEqual(nor(foreign),snap);
const invalid=await boot();kit(invalid,0,55);entry(invalid)[100]^=1;
const inv=nor(invalid).slice();
assert.equal(invalid.web_ud_library_write(0,0),INVALID);assert.deepEqual(nor(invalid),inv);
console.log('PASS: A/B fallback, recoverable damaged newest copy, foreign and invalid records blocked without writes');

 // Distinct kits and metadata on all four tracks, including reference protection on T4.
const q=await boot();
for(let t=0;t<4;t++){kit(q,10+t,21+t);assert.equal(q.web_ud_library_write(10+t,0),OK);}
const pr=project(q);pr.fill(0);pr[0]=1;pr.set([10,11,12,13],1);pr.set(new TextEncoder().encode('FOUR TRACKS'),8);
for(let t=0;t<4;t++){const o=24+t*32;pr[o]=t+2;pr[o+1]=80+t;pr[o+18]=60+t;}
const expected=pr.slice();assert.equal(q.web_ud_project_write(5,2),OK);
assert.equal(q.web_ud_library_refs(13),1<<22);
function check4(e){for(let t=0;t<4;t++){assert.equal(e.web_ud_track_get(t,0,0,12),21+t);assert.equal(e.web_ud_glo_state(3,t,0),t+2);assert.equal(e.web_ud_glo_state(4,t,0),80+t);assert.equal(e.web_ud_glo_state(5,t,8),60+t);}}
assert.equal(q.web_ud_project_recall(5,2),OK);check4(q);
const original=nor(q).slice();
const reboot=await boot(original);assert.equal(reboot.web_ud_project_read(5,2),OK);assert.deepEqual(project(reboot),expected);assert.equal(reboot.web_ud_project_recall(5,2),OK);check4(reboot);
// Test every interrupted erase, payload write and final header commit.
for(let n=0;n<12;n++){
 const interrupted=await boot(original);project(interrupted).set(expected);project(interrupted)[25]=99;
 interrupted.web_ud_flash_fail_after(n);const rc=interrupted.web_ud_project_write(5,2);
 const after=await boot(nor(interrupted).slice());assert.equal(after.web_ud_project_read(5,2),OK);
 assert.equal(project(after)[25],rc===OK?99:80,'whole record after interruption '+n);
}
// Corrupt last referenced kit: recall must not modify any live track or setting.
const bad=original.slice();bad[0xa0000+Math.floor(13/3)*8192+4096+256+1184+100]^=1;
const broken4=await boot(bad);for(let t=0;t<4;t++){broken4.web_ud_track_set(t,0,0,12,90+t);broken4.web_ud_track_rx(t,12+t);}
assert.notEqual(broken4.web_ud_project_recall(5,2),OK);
for(let t=0;t<4;t++){assert.equal(broken4.web_ud_track_get(t,0,0,12),90+t);assert.equal(broken4.web_ud_glo_state(3,t,0),12+t);}
console.log('PASS: distinct four-track recall, T4 reference protection, project power-cut recovery and all-or-nothing invalid-kit recall');

// Panel capture uses actual slot associations and refuses unsaved kit edits.
const panel=await boot();
for(let t=0;t<4;t++){
 assert.equal(panel.web_ud_track_set(t,0,0,12,40+t),0);
 assert.equal(panel.web_ud_capture_track(t,t,0),OK);
 assert.equal(panel.web_ud_track_ref(t),t+1);
}
assert.equal(panel.web_ud_capture_project(0,0),OK);
panel.web_ud_track_set(2,0,0,12,75);
assert.equal(panel.web_ud_capture_project(0,1),10);
assert.equal(panel.web_ud_capture_track(2,2,0),REFERENCED);
assert.equal(panel.web_ud_capture_track(2,2,1),OK);
assert.equal(panel.web_ud_capture_project(0,1),OK);
assert.equal(panel.web_ud_project_recall(0,0),OK);
assert.equal(panel.web_ud_track_get(2,0,0,12),75,'reference replacement propagates');
for(let t=0;t<4;t++)assert.equal(panel.web_ud_track_ref(t),t+1);
console.log('PASS: capture assigns kit references, refuses unsaved edits, and requires explicit referenced replacement');

 // Reproduce an accidental reused slot with different kit on another track.
const dup=await boot();
assert.equal(dup.web_ud_capture_track(0,0,0),OK);
const beforeDup=nor(dup).slice();
assert.equal(dup.web_ud_capture_track(1,0,0),REFERENCED);
assert.equal(dup.web_ud_store_bad_track(),1);
assert.deepEqual(nor(dup),beforeDup);
assert.equal(dup.web_ud_track_ref(1),0);
assert.equal(dup.web_ud_capture_track(1,0,1),OK);
assert.equal(dup.web_ud_capture_project(0,0),10);
assert.equal(dup.web_ud_store_bad_track(),1);
assert.equal(dup.web_ud_capture_track(0,1,0),OK);
assert.equal(dup.web_ud_capture_track(2,2,0),OK);
assert.equal(dup.web_ud_capture_track(3,3,0),OK);
assert.equal(dup.web_ud_capture_project(0,0),OK);
console.log('PASS: shared-slot overwrite requires explicit authorization, exact mismatching track identified, recovery by distinct slots');

const partial=await boot();
assert.equal(partial.web_ud_capture_project(0,0),EMPTY);
for(let count=1;count<=4;count++){
 const track=count-1;
 assert.equal(partial.web_ud_track_set(track,0,0,12,30+track),OK);
 assert.equal(partial.web_ud_capture_track(track,track,0),OK);
 assert.equal(partial.web_ud_capture_project(0,count-1),OK);
 assert.equal(partial.web_ud_project_read(0,count-1),OK);
 assert.deepEqual(Array.from(project(partial).subarray(1,5)),Array.from({length:4},(_,i)=>i<count?i:255));
}
for(let count=1;count<=4;count++){
 assert.equal(partial.web_ud_project_recall(0,count-1),OK);
 for(let track=0;track<4;track++){
   assert.equal(partial.web_ud_track_ref(track),track<count?track+1:0);
   assert.equal(partial.web_ud_track_get(track,0,0,11),track<count?1:0);
 }
}
const partialReboot=await boot(nor(partial).slice());
assert.equal(partialReboot.web_ud_project_recall(0,0),OK);
assert.equal(partialReboot.web_ud_track_ref(0),1);
assert.equal(partialReboot.web_ud_track_ref(3),0);
console.log('PASS: one through four assigned kits, zero rejected, unassigned tracks silent on recall and reboot');

/* Power cuts in blank banks, including partial page programs and headers.
 * An interrupted first save must remain retryable, not a permanent lock.
 * Foreign data without the intent remains protected (tested above). */
const emptyBoot=await boot(),emptyImage=nor(emptyBoot).slice();
for(const mode of ['kit','project']){
 const seed=await boot(emptyImage);
 let old,desired,read,write,bytes;
 if(mode==='kit'){
  desired=kit(seed,0,66);bytes=entry;
  read=e=>e.web_ud_library_read(0);write=e=>e.web_ud_library_write(0,0);
 }else{
  kit(seed,0,66);assert.equal(seed.web_ud_library_write(0,0),OK);
  ref(seed,0,'FIRST SECTION');desired=project(seed).slice();bytes=project;
  read=e=>e.web_ud_project_read(0,0);write=e=>e.web_ud_project_write(0,0);
 }
 const base=nor(seed).slice();
 for(let cut=0;cut<(mode==='kit'?18:16);cut++)for(const torn of [0,7,127]){
  const f=await boot(base);bytes(f).set(desired);f.web_ud_flash_torn(cut,torn);write(f);
  const r=await boot(nor(f).slice());const rc=read(r);
  assert.ok(rc===OK||rc===EMPTY,mode+' first write recovery '+cut+'/'+torn+' rc='+rc);
  if(rc===OK)assert.deepEqual(bytes(r),desired);
  bytes(r).set(desired);assert.equal(write(r),OK,mode+' retry '+cut+'/'+torn);
  assert.equal(read(r),OK);assert.deepEqual(bytes(r),desired);
 }
}
// Repeat the cut during the retry's erase: recovery evidence in B must
// survive erasing A, and unrelated banks must never change.
const seedAgain=await boot(emptyImage),retryKit=kit(seedAgain,0,42);
seedAgain.web_ud_flash_torn(4,100);assert.notEqual(seedAgain.web_ud_library_write(0,0),OK);
const retry1=await boot(nor(seedAgain).slice());assert.equal(retry1.web_ud_library_read(0),EMPTY);
entry(retry1).set(retryKit);retry1.web_ud_flash_torn(1,512);assert.notEqual(retry1.web_ud_library_write(0,0),OK);
const retry2=await boot(nor(retry1).slice());assert.equal(retry2.web_ud_library_read(0),EMPTY);
entry(retry2).set(retryKit);assert.equal(retry2.web_ud_library_write(0,0),OK);
assert.equal(retry2.web_ud_library_read(0),OK);assert.deepEqual(entry(retry2),retryKit);
assert.deepEqual(nor(retry2).slice(0xa2000),emptyImage.slice(0xa2000));
console.log('PASS: first kit/project write recovery with partial erase, intent, payload, commit header and repeated retry interruptions');
/* A saved current performance survives interruptions in every sector erase,
 * payload page, and final commit. Verify all four tracks, EQ and FX. */
const perf=await boot();
for(let t=0;t<4;t++)perf.web_ud_track_set(t,0,0,12,20+t);
perf.web_ud_eq_test(0,5);perf.web_ud_fx_set_test(1,0,23);
assert.equal(perf.web_ud_snapshot_save(),2);
const perfBase=nor(perf).slice();
for(let cut=0;cut<24;cut++)for(const torn of [0,7,127]){
 const f=await boot(perfBase);
 for(let t=0;t<4;t++)f.web_ud_track_set(t,0,0,12,80+t);
 f.web_ud_eq_test(0,-7);f.web_ud_fx_set_test(1,0,41);
 f.web_ud_flash_torn(cut,torn);f.web_ud_snapshot_save();
 const r=await boot(nor(f).slice());assert.equal(r.web_ud_snapshot_load(),3);
 const v=r.web_ud_track_get(0,0,0,12);assert.ok(v===20||v===80,'snapshot old or new '+cut+'/'+torn);
 for(let t=0;t<4;t++)assert.equal(r.web_ud_track_get(t,0,0,12),v+t);
 assert.equal(r.web_ud_eq_test(0,-999),v===20?5:-7);
 assert.equal(r.web_ud_fx_value(1,0),v===20?23:41);
}
console.log('PASS: complete performance power-cut recovery, coherent four-track kits, EQ and FX');

// Two valid generations exist; tear an erase or program of the inactive
// older generation during the third write. Neighbor records must survive.
for(const kind of ['kit','project']){
 const e=await boot(emptyImage);
 const records=kind==='kit'?entry:project;
 const save=kind==='kit'?x=>x.web_ud_library_write(0,0):x=>x.web_ud_project_write(0,0);
 const load=kind==='kit'?x=>x.web_ud_library_read(0):x=>x.web_ud_project_read(0,0);
 kit(e,0,12);assert.equal(e.web_ud_library_write(0,0),OK);
 let a,b,c;
 if(kind==='kit'){
  a=kit(e,0,12);b=kit(e,0,34);c=kit(e,0,56);
  kit(e,1,77);assert.equal(e.web_ud_library_write(1,0),OK);
 }else{
  ref(e,0,'OLD SECTION');a=project(e).slice();b=a.slice();b[25]=90;c=a.slice();c[25]=70;
  ref(e,0,'NEIGHBOR');assert.equal(e.web_ud_project_write(0,1),OK);
 }
 for(const d of [a,b]){records(e).set(d);assert.equal(save(e),OK);}
 const baseline=nor(e).slice();
 for(let cut=0;cut<(kind==='kit'?16:14);cut++)for(const n of [0,1,127]){
  const f=await boot(baseline);records(f).set(c);f.web_ud_flash_torn(cut,n);save(f);
  const r=await boot(nor(f).slice());assert.equal(load(r),OK);
  const actual=records(r).slice();assert.ok(actual.every((v,i)=>v===b[i])||actual.every((v,i)=>v===c[i]),kind+' old/new '+cut+'/'+n);
  if(kind==='kit'){assert.equal(r.web_ud_library_read(1),OK);assert.equal(r.web_ud_library_recall(1),OK);assert.equal(r.web_ud_device_get(0,0,12),77);}
  else{assert.equal(r.web_ud_project_read(0,1),OK);assert.equal(new TextDecoder().decode(project(r).slice(8,16)),'NEIGHBOR');}
  records(r).set(c);assert.equal(save(r),OK);assert.equal(load(r),OK);assert.deepEqual(records(r),c);
 }
}
console.log('PASS: repeated A/B updates survive torn inactive erase, payload and header with adjacent records intact');
// Deliberately create a checksum-correct but semantically invalid newest
// performance. The older semantically valid snapshot must be selected.
const corrupt=await boot(perfBase);
corrupt.web_ud_track_set(0,0,0,12,99);assert.equal(corrupt.web_ud_snapshot_save(),2);
const invalidPerf=nor(corrupt).slice(),view=new DataView(invalidPerf.buffer);
function snapshotCRC(data){let c=0xffffffff;for(const byte of data){c^=byte;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
invalidPerf[0xce000+256+4784]=255; // invalid system LOAD
view.setUint32(0xce000+12,snapshotCRC(invalidPerf.subarray(0xce000+256,0xce000+256+5020)),true);
view.setUint32(0xce000+16,snapshotCRC(invalidPerf.subarray(0xce000,0xce000+16)),true);
const fallbackPerf=await boot(invalidPerf);
assert.equal(fallbackPerf.web_ud_snapshot_load(),3);assert.equal(fallbackPerf.web_ud_track_get(0,0,0,12),20);
console.log('PASS: valid-checksum but invalid newest snapshot falls back to older valid performance');
