/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {DrumLibraryProtocol} from '../web/emu/drums-library-protocol.mjs';
import {SONG,PAT,SequenceProtocol,sequenceJSON,importSequences,describe} from '../web/sequencer-library-core.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
function settle(){for(let i=0;i<16;i++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function save(mode=0){press(7);if(mode)turn(4,mode);press(13);settle();assert.equal(e.web_sq_store_result(),0);}
assert.equal(e.web_ud_capture_track(0,0,1),0);
press(9);assert.equal(e.web_sq_test_hit(0,0,0,100,0,0,0),1);save();
press(3);press(13);
e.web_ud_eq_test(0,9);e.web_ud_eq_test(3,1);e.web_ud_track_rx(0,7);
save();
e.web_ud_eq_test(0,-8);e.web_ud_eq_test(3,0);e.web_ud_track_rx(0,12);
save(1); // SAVE AS NEW, same kit and pattern
assert.equal(e.web_sq_management(1),1);
turn(2,-1);
assert.equal(e.web_sq_management(1),0);
assert.equal(e.web_ud_eq_test(0,-999),9);
assert.equal(e.web_ud_eq_test(3,-999),1);
assert.equal(e.web_ud_saved_rx(0),7);
turn(2,1);
assert.equal(e.web_ud_eq_test(0,-999),-8);
assert.equal(e.web_ud_eq_test(3,-999),0);
assert.equal(e.web_ud_saved_rx(0),12);
const exchange=a=>{
 new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);
 const n=e.web_ud_wire_call(a.length,e.web_now_ms(),1);
 const r=new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();e.web_render(128);return r;
};
const protocol=new DrumLibraryProtocol(exchange);await protocol.connect();
const seq=new SequenceProtocol(protocol);
const map=await seq.capture();
const a=map.get(SONG|1),b=map.get(SONG|2);
assert.equal(a[0],2);assert.equal(a.length,96);assert.equal(b.length,96);
assert.equal(a[32],7);assert.equal(a[65],9);assert.equal(b[32],12);assert.equal(b[65],248);
assert.equal(describe(SONG|1,a).refs[0],1);
const restored=importSequences(JSON.parse(JSON.stringify(sequenceJSON(map))));
assert.deepEqual(restored.get(SONG|1),a);
// v1 song import remains valid and has no per-song override.
const legacy=new Uint8Array(36);legacy.set(a.subarray(0,32));legacy[0]=1;legacy.set(a.subarray(92),32);
await seq.write(SONG|3,legacy,new Uint8Array());
assert.deepEqual(await seq.read(SONG|3),legacy);
// Version 2 wire streaming/CRC roundtrip, including header split by transport.
await seq.write(SONG|4,a,new Uint8Array());
assert.deepEqual(await seq.read(SONG|4),a);
console.log('PASS: distinct performance recall from shared kit, v2 song backup/restore, v1 compatibility');
