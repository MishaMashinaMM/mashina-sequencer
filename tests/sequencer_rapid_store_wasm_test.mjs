/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {DrumLibraryProtocol,KIND,crc32} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();e.web_sq_test_init();
for(let j=0;j<120;j++)e.web_render(1024);
function wait(want){
 for(let i=0;i<120&&e.web_ud_device_store_status()===1;i++)e.web_render(1024);
 assert.equal(e.web_ud_device_store_status(),want);
 for(let i=0;i<4;i++)e.web_render(1024);
}
for(const cores of [1,2]){
 e.web_ud_device_cores(cores);
 for(let j=0;j<12;j++){
  const gain=j-6;
  e.web_ud_eq_test(0,gain);
  e.web_ud_device_store(1);
  // A second command must not replace the confirmed save before it commits.
  e.web_ud_device_store(2);
  wait(2);
  e.web_ud_eq_test(0,15);
  e.web_ud_device_store(2);wait(3);
  assert.equal(e.web_ud_eq_test(0,-999),gain);
 }
}
console.log('PASS: rapid queued SAVE ALL / LOAD ALL, pending-operation ownership, EQ recall in both emulated core modes');

function settle(){for(let j=0;j<12;j++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
e.web_ud_track_rx(0,7);
e.web_ud_device_midi(2,0xb0,88,127);settle();
assert.equal(e.web_ud_glo_state(3,0,0),1);
assert.equal(e.web_ud_saved_rx(0),7);
// The actual panel mapping is used for ARP and layer-bank selection.
press(2); // ARP (see panel mapping below; use encoder to reach BANK)
for(let j=0;j<4&&e.web_ud_ui_state(0)!==9;j++)press(2);
assert.equal(e.web_ud_ui_state(0),9);
press(13); // OCT+ = B
assert.equal(e.web_ud_bank_state(),5);
e.web_ud_device_store(1);wait(2);
e.web_ud_track_rx(0,3);
press(12); // OCT- = A
assert.equal(e.web_ud_bank_state(),3);
e.web_ud_device_store(2);wait(3);
assert.equal(e.web_ud_glo_state(3,0,0),1);
assert.equal(e.web_ud_saved_rx(0),7);
assert.equal(e.web_ud_bank_state(),5);
const exchange=a=>{
 new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);
 const n=e.web_ud_wire_call(a.length,e.web_now_ms(),1);
 const r=new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();e.web_render(128);return r;
};
const protocol=new DrumLibraryProtocol(exchange);await protocol.connect();
const full=await protocol.read(KIND.CURRENT,0);
assert.equal(full.data.length,5020);
assert.equal(full.data[1196],0x95); // RX1, enabled B
const legacy=full.data.slice();legacy[1196]=0;
await protocol.write(KIND.CURRENT,0,legacy,full.crc);
assert.equal(e.web_ud_glo_state(3,0,0),7);
assert.equal(e.web_ud_bank_state(),0);
const before=await protocol.read(KIND.CURRENT,0);
await protocol.write(KIND.CURRENT,0,full.data,before.crc);
assert.equal(e.web_ud_bank_state(),5);assert.equal(e.web_ud_glo_state(3,0,0),1);
assert.equal((await protocol.read(KIND.CURRENT,0)).crc,crc32(full.data));
const bad=full.data.slice();bad[1196]=0xff;
const scratch=new Uint8Array(e.memory.buffer,e.web_ud_validate_buffer(),bad.length);scratch.set(bad);
assert.equal(e.web_ud_validate_record(KIND.CURRENT,bad.length),0);
console.log('PASS: SAVE ALL and Web Library retain CC88 override and A/B bank; old zero extension defaults; invalid flags rejected');
