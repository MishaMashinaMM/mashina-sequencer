/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
async function boot(snapshot){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(snapshot)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(snapshot);
 e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();return e;
}
let e=await boot();
function snapshot(){return Uint8Array.from(new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()));}
function settle(){for(let j=0;j<8;j++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);e.web_render(512);e.web_render(512);}
function arm(){e.web_buttons(1<<1);for(let j=0;j<40;j++)e.web_render(1024);e.web_buttons(0);e.web_render(512);assert.equal(e.web_sq_live_state(0),1);}
function midi(status,n){e.web_ud_device_midi(1,status,n,100);e.web_render(128);}
const bank=()=>e.web_sq_bank_state(0),playing=()=>e.web_sq_test_state(3),queued=()=>e.web_sq_bank_state(2);
assert.equal(e.web_sq_seed_banks(),0);e=await boot(snapshot());
press(1);assert.equal(bank(),0);assert.equal(e.web_sq_bank_state(5),1);
turn(2,1);assert.equal(bank(),1);assert.equal(e.web_sq_bank_state(5),17);assert.equal(e.web_sq_live_state(6),120);assert.equal(e.web_sq_live_state(7),100);
turn(0,1);turn(3,15);turn(4,-9);turn(5,-10);turn(6,3);settle();
const bpm=e.web_sq_live_state(6),level=e.web_sq_live_state(7),filter=e.web_sq_test_djf(),trn=e.web_sq_bank_state(7);
turn(2,-1);assert.equal(bank(),0);assert.equal(e.web_sq_live_state(6),bpm);
press(7);assert.equal(e.web_sq_store_result(),0);
e=await boot(snapshot());press(1);assert.equal(e.web_sq_live_state(6),bpm);assert.equal(e.web_sq_live_state(7),level);assert.equal(e.web_sq_test_djf(),filter);assert.equal(e.web_sq_bank_state(7),trn);
arm();midi(0x9f,36);assert.equal(playing(),0);midi(0x9f,37);assert.equal(queued(),2);
turn(2,1);assert.equal(bank(),1);assert.equal(playing(),0);assert.equal(queued(),2);assert.equal(e.web_sq_live_state(0),1);
for(let j=0;j<100&&playing()!==1;j++)e.web_render(512);
assert.equal(playing(),1);assert.equal(e.web_sq_bank_state(3),0);
midi(0x9f,37);assert.equal(e.web_sq_live_state(3),255,'old MIDI mapping ignored');
midi(0x9e,37);assert.equal(queued(),18);assert.equal(e.web_sq_bank_state(4),1);
turn(2,1);assert.equal(bank(),2);assert.equal(queued(),18);assert.equal(playing(),1);
for(let j=0;j<100&&playing()!==17;j++)e.web_render(512);
assert.equal(playing(),17);assert.equal(e.web_sq_live_state(0),1);
turn(2,-2);assert.equal(bank(),0);assert.equal(playing(),17);
e.web_keys(1<<0);e.web_render(128);e.web_keys(0);e.web_render(128);
assert.equal(queued(),1);
for(let j=0;j<100&&playing()!==0;j++)e.web_render(512);
assert.equal(playing(),0);assert.equal(e.web_sq_live_state(6),bpm);assert.equal(e.web_sq_live_state(7),level);
press(1);for(let j=0;j<100&&e.web_sq_live_state(0);j++)e.web_render(512);assert.equal(e.web_sq_live_state(0),0);
turn(2,15);assert.equal(bank(),15);turn(0,-2);turn(3,1);settle();assert.equal(e.web_sq_bank_state(1),1);
turn(2,-1);assert.equal(bank(),15,'unsaved bank not discarded');press(7);assert.equal(e.web_sq_store_result(),0);
turn(2,-1);assert.equal(bank(),14);
e=await boot(snapshot());press(1);turn(2,15);assert.equal(bank(),15);assert.equal(e.web_sq_bank_state(5),1);
console.log('PASS: 16 LIVE banks, shared settings after reboot, independent MIDI maps, 18-entry cache, queued IDs across full-bank changes, empty bank, bank save and local keys');
