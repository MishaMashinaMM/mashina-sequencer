/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {crc32} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();e.web_sq_test_init();
const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const pcm=Uint8Array.from({length:10000},(_,i)=>Math.round(Math.sin(i*.14)*90)&255);
const h=new Uint8Array(512),d=new DataView(h.buffer);
h.set(new TextEncoder().encode('SMP3'));d.setUint32(4,3,true);d.setUint32(8,1,true);d.setUint32(12,pcm.length,true);d.setUint32(16,crc32(pcm),true);d.setUint32(24,pcm.length,true);d.setUint32(28,22050,true);h.set(new TextEncoder().encode('TEST PCM'),32);d.setUint32(508,crc32(h.subarray(0,508)),true);
nor.set(h,0x97000);nor.set(pcm,0x97200);assert.equal(e.web_ud_smp_reload(),pcm.length);
assert.equal(e.web_sq_test_hit(0,0,0,128,0,0,1),1);
assert.equal(e.web_sq_test_hit(0,0,1,90,-25,7,1),1);
e.web_sq_test_start(0);e.web_render(1024);assert.equal(e.web_sq_test_state(2),1);
for(let j=0;j<30;j++)e.web_render(512);
assert.ok(e.web_sq_test_state(2)>=2);assert.equal(e.web_sq_test_state(0),1);
e.web_sq_test_stop();assert.equal(e.web_sq_test_state(0),0);
console.log('PASS: RAM sequencer first hit, timing-offset hit and stop');
