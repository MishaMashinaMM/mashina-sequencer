/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {crc32} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();
const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const baseline=nor.slice();
for(let k=0;k<16;k++)assert.equal(e.web_ud_smp_length(k),0);
const readName=i=>{const p=e.web_ud_smp_name(i);return new TextDecoder().decode(new Uint8Array(e.memory.buffer,p,17)).split('\0')[0];};
assert.equal(readName(0),'SAMPLE 01');
assert.deepEqual(nor,baseline,'empty bank boot never writes flash');
console.log('PASS: empty sample bank and fixed slot names, no embedded audio or NOR mutation');
const pcm=Uint8Array.from({length:10000},(_,i)=>Math.round(Math.sin(i*.14)*90)&255);
const h=new Uint8Array(512),d=new DataView(h.buffer);
h.set(new TextEncoder().encode('SMP3'));d.setUint32(4,3,true);d.setUint32(8,1,true);d.setUint32(12,pcm.length,true);d.setUint32(16,crc32(pcm),true);
d.setUint32(24,pcm.length,true);d.setUint32(28,22050,true);h.set(new TextEncoder().encode('TEST PCM'),32);d.setUint32(508,crc32(h.subarray(0,508)),true);
nor.set(h,0x97000);nor.set(pcm,0x97200);assert.equal(e.web_ud_smp_reload(),pcm.length);
e.web_ud_init();
assert.equal(e.web_ud_model_count(),1);
for(const id of [10,15,19,20,21,22])assert.notEqual(e.web_ud_set(0,0,2,id),0,'retired synthesis model '+id);
for(let p=0;p<16;p++)for(let j=0;j<2;j++)assert.equal(e.web_ud_get(p,j,2),23,'all default layers use SMP');assert.equal(e.web_ud_smp_length(1),0);
e.web_ud_init();
assert.equal(e.web_ud_set(0,0,2,23),0);assert.equal(e.web_ud_get(0,0,2),23);
assert.equal(e.web_ud_smp_slots(),16);assert.equal(e.web_ud_smp_capacity(),392704);assert.equal(e.web_ud_set(0,0,3,15),0);assert.equal(e.web_ud_hit_pad(0,127),0);assert.equal(e.web_ud_set(0,0,3,0),0);assert.equal(e.web_ud_set(0,0,52,100),1);
assert.equal(e.web_ud_set(0,0,48,100),1);
assert.equal(e.web_ud_set(0,0,16,100),1);
assert.equal(e.web_ud_hit_pad(0,127),1);
let energy=0;for(let i=0;i<60;i++){e.web_ud_render(512);for(const x of new Float32Array(e.memory.buffer,e.web_out_l(),512))energy+=Math.abs(x);}
assert.ok(energy>1);
e.web_ud_panic();e.web_ud_kit_save();const record=new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),e.web_ud_kit_size()).slice();
assert.equal(new TextDecoder().decode(record.slice(0,4)),'UDK7');
assert.equal(e.web_ud_kit_load(record.length),0);assert.equal(e.web_ud_get(0,0,2),23);
e.web_ud_kit_save();assert.deepEqual(new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),record.length),record);
assert.equal(e.web_ud_set(0,0,3,1),0);assert.equal(e.web_ud_hit_pad(0,127),0);
nor[0x97200]^=1;assert.equal(e.web_ud_smp_reload(),0);assert.equal(readName(0),'SAMPLE 01');assert.equal(e.web_ud_set(0,0,3,0),0);assert.equal(e.web_ud_hit_pad(0,127),0);
console.log('PASS: validated flash PCM, sample engine, empty slots silent, invalid bank falls back to empty, disabled EDIT/LFO/V>S, UDK7 roundtrip');

// Full-size single bank: samples cross multiple noncontiguous sectors.
nor.fill(255,0x97000,0x9f000);
const raw=Uint8Array.from({length:392704},(_,i)=>(Math.round(Math.sin(i*.04)*100)&255));
d.setUint32(8,2,true);d.setUint32(12,raw.length,true);d.setUint32(16,crc32(raw),true);d.setUint32(24,raw.length,true);d.setUint32(508,crc32(h.subarray(0,508)),true);
const sectors=[0x97000,0x98000,0x99000,0x9a000,0x9b000,0x9c000,0x9d000,0x9e000,0xdc000,0xdd000,0xde000,0xdf000,0xe5000,0xe6000,0xe7000,0x9f000,...Array.from({length:22},(_,i)=>0xb6000+4096*i),...Array.from({length:18},(_,i)=>0x81000+4096*i), ...Array.from({length:16},(_,i)=>0xa6000+4096*i),...Array.from({length:6},(_,i)=>0xd0000+4096*i),0xd8000,0xd9000,...Array.from({length:16},(_,i)=>0x71000+4096*i)];
const bank=new Uint8Array(393216);bank.set(h);bank.set(raw,512);for(let i=0;i<sectors.length;i++)nor.set(bank.subarray(i*4096,(i+1)*4096),sectors[i]);
assert.equal(e.web_ud_smp_reload(),raw.length);
function play(pitch){
 e.web_ud_init();assert.equal(e.web_ud_set(0,0,2,23),0);e.web_ud_set(0,0,6,pitch);e.web_ud_hit_pad(0,127);
 let sum=0,last=0;
 for(let i=0;i<10000;i++){
  e.web_ud_render(128);const pcm=new Float32Array(e.memory.buffer,e.web_out_l(),128);
  for(let j=0;j<128;j++)if(Math.abs(pcm[j])>.0001){sum+=Math.abs(pcm[j]);last=i*128+j;}
 }
 assert.ok(sum>10);return last;
}
const normal=play(0),higher=play(12),lower=play(-12);
assert.ok(Math.abs(normal/2-higher)<128);assert.ok(Math.abs(normal*2-lower)<256);
console.log('PASS: full sample bank across noncontiguous flash sectors and octave transposition duration');
