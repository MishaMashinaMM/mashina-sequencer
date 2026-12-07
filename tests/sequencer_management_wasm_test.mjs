/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
async function boot(snapshot){const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;e._initialize();e.web_nor_erase();if(snapshot)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(snapshot);e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();return e;}
let e=await boot();
const snapshot=()=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
const m=f=>e.web_sq_management(f),count=k=>e.web_sq_store_count(k),hit=id=>e.web_sq_test_get(id,0,0,0);
function notice(){return new TextDecoder().decode(new Uint8Array(e.memory.buffer,e.web_sq_notice(),40)).split('\0')[0];}
function settle(){for(let i=0;i<16;i++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function dialog(mode,dest){press(7);assert.ok(m(2));if(mode)turn(4,mode);assert.equal(m(3),mode);assert.equal(m(4),dest);}
function commit(){press(13);settle();assert.equal(e.web_sq_store_result(),0,notice());}
function save(mode,dest){dialog(mode,dest);commit();}
press(9);for(let j=0;j<30;j++)turn(2,1);assert.equal(m(0),0);assert.equal(count(1),0);
save(2,0);assert.equal(count(1),1);assert.equal(m(0),0);
assert.equal(e.web_sq_test_hit(0,0,0,70,0,0,0),1);save(0,0);
for(let j=0;j<30;j++)turn(2,1);assert.equal(m(0),0);
assert.equal(e.web_sq_test_hit(0,0,0,99,0,0,0),1);
dialog(1,1);press(12);assert.equal(m(0),0);assert.equal(count(1),1);
save(1,1);assert.equal(m(0),1);assert.equal(hit(1),99);assert.equal(hit(0),70);assert.equal(count(1),2);
save(2,2);assert.equal(m(0),2);assert.equal(hit(2),0);assert.equal(count(1),3);
press(4);turn(2,-30);assert.equal(m(0),0);turn(6,1);press(13);press(13);settle();assert.equal(e.web_sq_store_result(),0);assert.equal(count(1),2);
press(9);turn(2,-30);assert.equal(m(0),1);save(1,0);assert.equal(m(0),0);assert.equal(hit(0),99);
press(4);turn(4,1);press(13);assert.equal(m(0),0);assert.equal(m(4),3);press(12);assert.equal(count(1),3);
turn(4,1);press(13);commit();assert.equal(m(0),3);assert.equal(hit(3),99);assert.equal(count(1),4);
// Persist a live reference, then ensure deletion remains protected.
press(1);turn(0,-3);turn(3,1);press(7);assert.equal(e.web_sq_store_result(),0);
press(4);turn(2,-30);assert.equal(m(0),0);turn(6,1);press(13);press(13);settle();
assert.equal(e.web_sq_store_result(),-6);assert.equal(notice(),'USED IN LIVE BANK');assert.equal(count(1),4);
// Song browse, new, save-as, and hole reuse.
press(3);for(let j=0;j<30;j++)turn(2,1);assert.equal(m(1),0);assert.equal(count(2),0);
save(2,0);press(13);save(0,0);assert.equal(e.web_sq_store_song_rows(1),1);
save(1,1);assert.equal(e.web_sq_store_song_rows(2),1);assert.equal(e.web_sq_store_song_rows(1),1);
save(2,2);assert.equal(m(1),2);assert.equal(e.web_sq_store_song_rows(3),0);
turn(2,-30);assert.equal(m(1),0);turn(0,2);turn(5,1);press(13);press(13);settle();assert.equal(e.web_sq_store_result(),0);
save(1,0);assert.equal(m(1),0);assert.equal(e.web_sq_store_song_rows(1),1);
e=await boot(snapshot());assert.equal(count(1),4);assert.equal(count(2),3);assert.equal(hit(0),99);assert.equal(hit(1),99);assert.equal(hit(2),0);
console.log('PASS: existing-only browsing, explicit NEW, cancelled copy, SAVE AS NEW preserves source, first-free ID reuse, protected LIVE deletion and song copy after cold reboot');

 // Unsaved song transitions, all choices, both destinations.
press(3);turn(0,-4);press(13);assert.equal(m(5),1);
turn(2,1);assert.equal(m(6),7);turn(4,2);press(13);assert.equal(m(1),0);assert.equal(m(5),1);
turn(2,1);assert.equal(m(6),7);turn(4,1);press(13);assert.equal(m(1),1);assert.equal(m(5),0);assert.equal(e.web_sq_store_song_rows(1),1);
press(13);assert.equal(m(5),1);turn(2,-1);assert.equal(m(6),7);press(13);settle();assert.equal(e.web_sq_store_result(),0);assert.equal(m(1),0);assert.equal(e.web_sq_store_song_rows(2),2);
press(13);dialog(2,3);press(13);assert.equal(m(6),7);press(12);assert.equal(m(1),0);assert.equal(m(5),1);assert.equal(count(2),3);
dialog(2,3);press(13);assert.equal(m(6),7);turn(4,1);commit();assert.equal(m(1),3);assert.equal(e.web_sq_store_song_rows(1),1);
press(13);dialog(2,4);press(13);assert.equal(m(6),7);commit();assert.equal(m(1),4);assert.equal(e.web_sq_store_song_rows(4),1);assert.equal(e.web_sq_store_song_rows(5),0);
console.log('PASS: dirty song SAVE/DISCARD/CANCEL for NEW and PRESET navigation');
