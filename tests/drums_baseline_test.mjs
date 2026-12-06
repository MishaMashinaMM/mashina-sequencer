// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
const source=JSON.parse(readFileSync('factory/final-performance.json'));
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;
e._initialize(); e.web_nor_erase(); e.web_boot();
assert.equal(e.web_drums_engine_count(),4);
assert.deepEqual([0,1,2,3].map(i=>e.web_drums_engine_at(i)),[10,15,19,20]);
assert.deepEqual([0,1,2,3,4,5].map(i=>e.web_drums_track_engine(i)),[10,15,19,20,15,19]);
assert.equal(e.web_lib_slots(),96);
assert.deepEqual([0,1,2,3].map(i=>e.web_mpr_ref(i)),[33,34,35,36]);
for(let i=0;i<32;i++)assert.equal(e.web_test_user_preset(i),0);
const order=[92,85,89,95,86,87,88,90,91,93,94];
for(let i=0;i<11;i++){
  const p=e.web_factory_record(i);assert.ok(p);
  assert.deepEqual(Array.from(new Uint8Array(e.memory.buffer,p,304)),source.libraryPresets[order[i]],'exact source drum record '+i);
}
for(let i=11;i<96;i++)assert.equal(e.web_factory_record(i),0);
for(let i=0;i<180;i++)e.web_render(1024);
for(let i=0;i<11;i++){
  assert.equal(e.web_mpr_assign(0,32+i),0,'load drum kit '+i);
  assert.equal(e.web_drums_track_engine(0),source.libraryPresets[order[i]][2]);
  for(let j=0;j<20;j++)e.web_render(1024);
}
assert.notEqual(e.web_mpr_assign(0,43),0,'empty slot must not load');
assert.match(readFileSync('build/emu/index.html','utf8'),/-mashina-drums-baseline-v1/);
console.log('PASS: only four selectable drum engines, exact 11 original kits, empty remaining slots, startup refs and isolated emulator storage');
