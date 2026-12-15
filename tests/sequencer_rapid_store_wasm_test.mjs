/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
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
