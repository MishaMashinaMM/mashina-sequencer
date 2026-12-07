/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {DrumLibraryProtocol,p14,p32,pack7,crc32,u14} from '../web/emu/drums-library-protocol.mjs';
import {PAT,SONG,LIVE,MIDI,SequenceProtocol,sequenceJSON,importSequences,describe,renameObject,subset,planRestore} from '../web/sequencer-library-core.mjs';
import {capture,applyChanges,equal} from '../web/drums-library-core.mjs';
import {createValidator} from '../web/drums-library-validator.mjs';
import {encodeSampleBank,decodeSampleBank} from '../web/drums-sample-core.mjs';
import {fullJSON,importFull,captureComplete,restoreComplete} from '../web/sequencer-library-ui.mjs';

const wasm=readFileSync('build/emu/felucca.wasm'),{validate}=await createValidator(wasm);
async function boot(snapshot){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(snapshot)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(snapshot);
 e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
 let link=1;
 const exchange=a=>{
  new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);
  const n=e.web_ud_wire_call(a.length,e.web_now_ms(),link);
  const reply=new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();
  e.web_render(128);return reply;
 };
 const p=new DrumLibraryProtocol(exchange);await p.connect();
 return {e,p,s:new SequenceProtocol(p),snapshot:()=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice(),disconnect:()=>{link++;}};
}
const sameMap=(a,b)=>{assert.equal(a.size,b.size);for(const [k,d] of a)assert.deepEqual(b.get(k),d,'record '+k.toString(16));};
let source=await boot();
assert.equal(source.e.web_sq_seed_browser(),0);
assert.equal(source.e.web_sq_seed_long(),0);
assert.equal(source.e.web_sq_seed_banks(),0);
source=await boot(source.snapshot());
let m=await source.s.capture();
assert.equal([...m.keys()].filter(k=>(k&0xff000000)===PAT).length,505);
assert.equal(m.get(SONG|400).length,1232);
assert.equal(describe(SONG|400,m.get(SONG|400)).refs.length,24);
assert.ok(m.has(LIVE|16));
const original=m.get(PAT|40);assert.equal(describe(PAT|40,original).detail,'16 steps · 2 pads · 2 hits');
const edited=renameObject(PAT|40,original,'C RENAMED');assert.equal(describe(PAT|40,edited).name,'C RENAMED');
await source.s.write(PAT|40,edited,original);
m.set(PAT|40,edited);
const live=m.get(LIVE|1);
for(let i=3;i<=15;i++){await source.s.write(LIVE|i,live,new Uint8Array());m.set(LIVE|i,live);}
const global=live.slice();for(let i=0;i<16;i++){global[8+i*4]=global[9+i*4]=0;}global[2]=132;global[3]=0;
await source.s.write(LIVE|17,global,new Uint8Array());m.set(LIVE|17,global);
const midi=Uint8Array.of(1,2,0,1,0,1,12,0,50);
await source.s.write(MIDI,midi,new Uint8Array());m.set(MIDI,midi);
sameMap(m,await source.s.capture());
const file=JSON.parse(JSON.stringify(sequenceJSON(m)));
sameMap(m,importSequences(file));
const corrupted=structuredClone(file);corrupted.objects[0].crc32='00000000';assert.throws(()=>importSequences(corrupted),/checksum/);
const picked=subset(m,[SONG|400,LIVE|16]);assert.ok(picked.has(PAT|40));assert.equal(picked.size,27);
assert.throws(()=>planRestore(m,new Map([...m].filter(([k])=>k!==(PAT|40)))),/references missing pattern/);
await assert.rejects(()=>source.s.write(PAT|40,new Uint8Array(),edited),/referenced/i);
await assert.rejects(()=>source.s.write(PAT|40,original,original),/changed/i);
source.e.web_sq_test_hit(39,0,0,42,0,0,0);
await assert.rejects(()=>source.s.capture(),/Save edited/);
await assert.rejects(()=>source.s.write(PAT|40,original,edited),/Save all edited/);
source=await boot(source.snapshot());
sameMap(m,await source.s.capture());
// Complete backup schema includes exact kit, current, sample and sequence data.
// Change the kit and sample bank so a full restore must actually write
// all domains instead of testing sequence-only restoration.
source.e.web_ud_device_set(0,0,4,73);
assert.equal(source.e.web_ud_capture_track(0,0,1),0);
const sc=await source.p.sampleCapability(),sample=await source.p.readSampleBank();
const slots=decodeSampleBank(sample.data,sc.capacity);
slots[0]={name:'BACKUP TEST',rate:8000,pcm:Int8Array.from({length:513},(_,i)=>i%127-63)};
const normalized=encodeSampleBank(slots,sc.capacity);
await source.p.writeSampleBank(normalized,sample.fingerprint);
const complete=await captureComplete(source.p,validate);
const kc=complete.kits;
assert.deepEqual(complete.samples,normalized);
sameMap(m,complete.sequences);
const whole=fullJSON(kc,m,normalized),decoded=importFull(JSON.parse(JSON.stringify(whole)),validate,sc.capacity);
sameMap(m,decoded.sequences);assert.deepEqual(decoded.samples,normalized);assert.deepEqual(decoded.kits,kc);
// Import onto genuinely fresh storage, including the 300-row song and all banks.
let target=await boot();
const targetBefore=await captureComplete(target.p,validate);
const result=await restoreComplete(target.p,validate,targetBefore,decoded);sameMap(m,result.sequences);
target=await boot(target.snapshot());const restored=await captureComplete(target.p,validate);
sameMap(m,restored.sequences);
assert.deepEqual(restored.kits,kc);
assert.deepEqual(restored.samples,normalized);
console.log('PASS: actual complete backup restore, including changed kit, current performance flash save and changed sample bank, verified after reboot');
assert.equal(target.e.web_sq_store_song_rows(400),300);
assert.equal(target.e.web_sq_sync_state(0),2);
assert.equal(target.e.web_sq_sync_state(5),12);
assert.equal(target.e.web_sq_bank_state(5),1);
// Replace a multi-chunk song. Interrupt after the first inactive chunk is
// committed; the old song remains visible across power-cycle.
const sk=SONG|400,old=m.get(sk),newSong=renameObject(sk,old,'NEW LONG SONG');
const prep=await target.p.req([18,...p32(sk),...p32(newSong.length),...p32(crc32(old)),...p32(crc32(newSong)),0x59]),token=u14(prep,2);
for(let o=0;o<1120;o+=112)await target.p.req([19,...p14(token),...p32(o),112,...pack7(newSong.subarray(o,o+112))]);
target=await boot(target.snapshot());assert.deepEqual(await target.s.read(sk),old);
await target.s.write(sk,newSong,old);m.set(sk,newSong);
target=await boot(target.snapshot());sameMap(m,await target.s.capture());
// Incomplete upload and wrong CRC cannot publish a pattern.
const pk=PAT|65000,raw=m.get(PAT|40);
const prep2=await target.p.req([18,...p32(pk),...p32(raw.length),...p32(0),...p32(crc32(raw)^1),0x59]),t2=u14(prep2,2);
await target.p.req([19,...p14(t2),...p32(0),raw.length,...pack7(raw)]);
await assert.rejects(()=>target.p.req([20,...p14(t2),0x59]));
assert.equal((await target.s.read(pk)).length,0);
// Restoring a smaller set deletes obsolete arrangements before patterns.
const small=subset(m,[SONG|400,LIVE|16,MIDI]);const final=await target.s.restore(m,small);sameMap(small,final);
target=await boot(target.snapshot());sameMap(small,await target.s.capture());
console.log('PASS: 505 pattern IDs, hidden hits, streamed 300-row songs, 16 LIVE banks, global and MIDI settings, full backup JSON, CRC/stale/dirty/reference guards, interrupted song write and exact restore after reboot');
