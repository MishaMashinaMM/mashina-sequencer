/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
async function boot(snapshot){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(snapshot)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(snapshot);
 e.web_boot();e.web_sq_test_init();
 for(let j=0;j<120;j++)e.web_render(1024);
 return e;
}
let e=await boot();
function settle(){for(let j=0;j<16;j++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function save(){press(7);press(13);for(let j=0;j<100&&e.web_sq_store_busy();j++)e.web_render(1024);assert.equal(e.web_sq_store_busy(),0);assert.equal(e.web_sq_store_result(),0);}
function nor(){return new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());}
press(9);
assert.equal(e.web_sq_test_hit(0,4,31,127,-50,24,2),1);
press(4);turn(3,32);assert.equal(e.web_sq_test_length(0),32);
save();assert.equal(e.web_sq_store_count(1),1);
press(3);turn(0,-4);press(13);save();
assert.equal(e.web_sq_store_song_rows(1),1);assert.equal(e.web_sq_store_count(2),1);
press(1);turn(3,1);assert.equal(e.web_sq_live_state(14),1);press(7);
assert.equal(e.web_sq_store_busy(),0);assert.equal(e.web_sq_store_result(),0);assert.equal(e.web_sq_store_live_ref(0),1);
const snapshot=Uint8Array.from(nor());
assert.ok(snapshot.subarray(0x59000,0x71000).some(x=>x!==255));
e=await boot(snapshot);
assert.equal(e.web_sq_test_length(0),32);assert.equal(e.web_sq_test_get(0,4,31,0),127);
assert.equal(e.web_sq_test_get(0,4,31,1)|0,-50);
assert.equal(e.web_sq_test_get(0,4,31,2),24);
assert.equal(e.web_sq_test_get(0,4,31,3),2);
assert.equal(e.web_sq_live_state(12),1);assert.equal(e.web_sq_store_live_ref(0),1);
// A normal legacy erase must still be denied for both neighbors and SQ region.
assert.notEqual(e.web_ud_legacy_write(0x59000),0);
assert.notEqual(e.web_ud_legacy_write(0x71000),0);
// Panel save, torn program, reboot: previously committed pattern survives.
press(9);assert.equal(e.web_sq_test_hit(0,4,31,88,0,0,1),1);
e.web_ud_flash_torn(1,2);press(7);press(13);settle();
assert.notEqual(e.web_sq_store_result(),0);
const torn=Uint8Array.from(nor());e=await boot(torn);
assert.equal(e.web_sq_test_get(0,4,31,0),127);
console.log('PASS: physical SAVE pattern/song/LIVE, emulated NOR reboot, torn-save recovery, legacy write gates');

e=await boot();assert.equal(e.web_sq_seed_long(),0);
const large=Uint8Array.from(nor());e=await boot(large);
assert.equal(e.web_sq_store_count(1),24);assert.equal(e.web_sq_store_song_rows(400),300);
assert.equal(e.web_sq_live_state(12),300);assert.equal(e.web_sq_live_state(13),255);
assert.equal(e.web_ud_capture_track(0,0,1),0);press(3);
e.web_buttons(1<<10);e.web_render(512);e.web_buttons(0);e.web_render(512);
assert.equal(e.web_sq_test_state(0),1);
let last=-1;
for(let j=0;j<1500&&e.web_sq_test_state(0);j++){
 const row=e.web_sq_test_play_row();
 assert.ok(row===last||row===last+1,'unexpected row '+row+' after '+last);
 assert.equal(e.web_sq_test_state(3),255+row%24);
 last=row;e.web_render(1024);
}
assert.equal(last,299);assert.equal(e.web_sq_test_state(0),0);
console.log('PASS: cold-boot 24 flash patterns (IDs 256–279), 300-row song, cache eviction and complete streamed playback');
