/* SPDX-License-Identifier: GPL-3.0-only
 * Standalone Node regression for the mobile fixture and library transfer
 * code. Uses real WASM, no browser, network, physical MIDI, or fake replies.
 * Run from repository root after building the emulator and copying protocol.
 */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {DrumLibraryProtocol} from '../web/emu/drums-library-protocol.mjs';
import {createValidator} from '../web/drums-library-validator.mjs';
import {captureComplete,restoreComplete,fullJSON,importFull} from '../web/sequencer-library-ui.mjs';
import {KIND,renamed,nameOf} from '../web/drums-library-core.mjs';
import {decodeSampleBank,encodeSampleBank,stageSample} from '../web/drums-sample-core.mjs';
import {subset,SONG} from '../web/sequencer-library-core.mjs';
const wasm=readFileSync('build/emu/felucca.wasm'),starter=readFileSync('build/emu/starter-samples.bin');
const {validate}=await createValidator(wasm);
async function boot(image,seed=false){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
 if(image)nor.set(image);if(seed)nor.set(starter,0x71000);
 e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
 const p=new DrumLibraryProtocol(a=>{
  new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);
  const n=e.web_ud_wire_call(a.length,e.web_now_ms(),1);
  const d=new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();e.web_render(128);return d;
 });await p.connect();return {e,p,image:()=>nor.slice()};
}
const empty=await boot();assert.notEqual(empty.e.web_ud_library_read(0),0);
const seeded=await boot(null,true);assert.equal(seeded.e.web_ud_library_read(0),0);
assert.equal(seeded.e.web_sq_seed_long(),0);
const src=await boot(seeded.image()),before=await captureComplete(src.p,validate);
assert.equal(before.kits.kits.filter(d=>d[0]).length,1);
assert.equal(decodeSampleBank(before.samples,before.capacity).filter(Boolean).length,16);
assert.equal(before.sequences.size,25);assert.equal(subset(before.sequences,[SONG|400]).size,25);
console.log('PASS: starter fixture, kit, 16 samples, 24 pattern dependencies and song');
const desired=importFull(JSON.parse(JSON.stringify(fullJSON(before.kits,before.sequences,before.samples))),validate,before.capacity);
desired.kits.kits[1]=renamed(KIND.KIT,desired.kits.kits[0],'TOUCH KIT');
const slots=stageSample(decodeSampleBank(desired.samples,before.capacity),0,{name:'PHONE HIT',rate:8000,pcm:Int8Array.from({length:800},(_,i)=>i%100)});
desired.samples=encodeSampleBank(slots,before.capacity);
assert.equal(decodeSampleBank(desired.samples,before.capacity)[0].name,'PHONE HIT');
await restoreComplete(src.p,validate,before,desired);
const rebooted=await boot(src.image()),after=await captureComplete(rebooted.p,validate);
assert.equal(nameOf(KIND.KIT,after.kits.kits[1]),'TOUCH KIT');
assert.deepEqual(after.samples,desired.samples);assert.deepEqual(after.sequences,desired.sequences);
console.log('PASS: complete backup, kit and prepared bank write/readback, exact samples and sequences after reboot');
