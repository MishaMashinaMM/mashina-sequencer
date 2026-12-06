/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {crc32} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();
const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const pcm=Uint8Array.from({length:10000},(_,i)=>Math.round(Math.sin(i*.14)*90)&255);
const h=new Uint8Array(512),d=new DataView(h.buffer);
h.set(new TextEncoder().encode('SMP3'));d.setUint32(4,3,true);d.setUint32(8,1,true);d.setUint32(12,pcm.length,true);d.setUint32(16,crc32(pcm),true);d.setUint32(24,pcm.length,true);d.setUint32(28,22050,true);h.set(new TextEncoder().encode('TEST PCM'),32);d.setUint32(508,crc32(h.subarray(0,508)),true);
nor.set(h,0x97000);nor.set(pcm,0x97200);assert.equal(e.web_ud_smp_reload(),pcm.length);
assert.equal(e.web_ud_saved_rx(0),0);
for(let t=1;t<4;t++){
 assert.notEqual(e.web_ud_track_set(t,0,0,4,100),0);
 assert.equal(e.web_ud_track_get(t,0,0,2),-1);
 assert.notEqual(e.web_ud_track_rx(t,1),0);
}
const hit=ch=>{e.web_ud_probe_clear_voices();e.web_ud_device_midi(1,0x90|(ch-1),36,100);e.web_render(1024);return e.web_ud_device_busy();};
for(let ch=1;ch<=16;ch++)assert.ok(hit(ch)>0,'ANY accepts channel '+ch);
for(let ch=1;ch<=16;ch++){
 assert.equal(e.web_ud_track_rx(0,ch),0);
 assert.ok(hit(ch)>0,'selected channel '+ch);
 assert.equal(hit(ch%16+1),0,'other channel rejected');
}
assert.equal(e.web_ud_track_rx(0,17),1);
e.web_ud_track_rx(0,9);e.web_ud_snapshot_save();e.web_ud_track_rx(0,2);e.web_ud_snapshot_load();assert.equal(e.web_ud_saved_rx(0),9);
assert.ok(hit(9)>0);assert.equal(hit(2),0);
console.log('PASS: one active track, ANY and all 16 individual channels, independent persistence, no extra track access');
