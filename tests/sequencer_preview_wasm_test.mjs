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

// Song with two count-in patterns, 2 passes of 2+3 repeats.
for(const probability of [0,100]){
 e.web_sq_test_song(probability);assert.equal(e.web_sq_test_state(3),2);
 for(let j=0;j<150&&e.web_sq_test_state(0);j++)e.web_render(512);
 assert.equal(e.web_sq_test_state(0),0);
 assert.equal(e.web_sq_test_state(2),probability?6:12);
}
e.web_sq_test_rec(1);e.web_sq_test_start(0);
e.web_ud_device_midi(1,0x90,36,72);e.web_render(1024);
assert.equal(e.web_sq_test_get(0,0,0,0),72);
assert.equal(e.web_sq_test_get(0,0,0,1),0);
assert.equal(e.web_sq_test_get(0,0,0,3),2);
e.web_sq_test_stop();e.web_sq_test_rec(0);
console.log('PASS: finite song repetitions, count-in, randomized arrangement and MIDI capture');
// Real physical panel handlers and framebuffer snapshots, not a parallel mock UI.
import {mkdirSync,writeFileSync} from 'node:fs';
mkdirSync('build/emu/screens',{recursive:true});
function settle(){for(let i=0;i<8;i++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function shot(name){
 const pix=new Uint16Array(e.memory.buffer,e.web_screen(),240*240),rgb=new Uint8Array(240*240*3);
 for(let i=0;i<pix.length;i++){const v=pix[i];rgb[i*3]=Math.round(((v>>11)&31)*255/31);rgb[i*3+1]=Math.round(((v>>5)&63)*255/63);rgb[i*3+2]=Math.round((v&31)*255/31);}
 writeFileSync('build/emu/screens/'+name+'.ppm',Buffer.concat([Buffer.from('P6\n240 240\n255\n'),Buffer.from(rgb)]));
}
press(9);assert.equal(e.web_ud_ui_state(0),12);
e.web_sq_test_hit(0,0,0,127,0,0,0);
turn(3,1);assert.equal(e.web_sq_test_get(0,0,0,0),128);
turn(3,1);assert.equal(e.web_sq_test_get(0,0,0,0),0);
turn(3,1);assert.equal(e.web_sq_test_get(0,0,0,0),1);
shot('01-seq');press(4);assert.equal(e.web_ud_ui_state(0),4);shot('02-edit');
press(3);assert.equal(e.web_ud_ui_state(0),8);shot('03-arrangement');
for(let page=1;page<4;page++){turn(1,1);assert.equal(e.web_sq_test_state(4),page);shot('0'+(3+page)+'-song');}
press(5);assert.equal(e.web_ud_ui_state(0),6);turn(6,-20);assert.ok(e.web_sq_test_djf()<0);shot('07-mixer');
press(1);assert.equal(e.web_ud_ui_state(0),0);shot('08-sel');
console.log('PASS: physical panel navigation, velocity wrap and global DJ filter');
