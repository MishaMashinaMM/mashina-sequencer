/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;e._initialize();e.web_nor_erase();e.web_boot();
const run=(n=4)=>{for(let i=0;i<n;i++)e.web_render(128);};
run(900);
const rx=()=>[0,1,2,3].map(t=>e.web_ud_glo_state(3,t,0));
const saved=()=>[0,1,2,3].map(t=>e.web_ud_saved_rx(t));
const busy=()=>[0,1,2,3].map(t=>!!e.web_ud_track_busy(t));
const cc=(num,value,ch=0,source=1)=>{assert.ok(e.web_ud_device_midi(source,0xb0+ch,num,value));run(1);};
const hit=(channel,source=1)=>{e.web_ud_probe_clear_voices();assert.ok(e.web_ud_device_midi(source,0x90+channel-1,36,100));run(1);return busy();};
const base=[4,5,6,3];
for(let t=0;t<4;t++){
 assert.equal(e.web_ud_track_rx(t,base[t]),0);
 for(let j=0;j<2;j++){assert.equal(e.web_ud_track_set(t,0,j,1,j===0?1:0),0);assert.equal(e.web_ud_track_set(t,0,j,7,0),0);}
 for(const [field,value] of [[0,36],[11,1],[45,0],[46,0],[47,0]])assert.equal(e.web_ud_track_set(t,0,0,field,value),0);
}
assert.deepEqual(rx(),base);
assert.deepEqual(hit(4),[true,false,false,false]);
cc(88,127,9,1);assert.deepEqual(rx(),[1,5,6,3]);
cc(89,0,15,2);assert.deepEqual(rx(),[1,2,6,3]);
cc(90,127,12,3);assert.deepEqual(rx(),[1,2,1,3]);
assert.deepEqual(saved(),base);
assert.deepEqual(hit(1,4),[true,false,true,false]);
assert.deepEqual(hit(2,2),[false,true,false,false]);
assert.deepEqual(hit(3,1),[false,false,false,true]);
assert.deepEqual(hit(4),[false,false,false,false]);
cc(90,63,2,4);cc(89,64,6,4);assert.deepEqual(rx(),[1,1,2,3]);
assert.deepEqual(hit(1),[true,true,false,false]);
assert.deepEqual(hit(2),[false,false,true,false]);
cc(90,0);assert.deepEqual(rx(),[1,1,2,3],'direct set, not toggle');
assert.equal(e.web_ud_track_set(2,0,0,45,1),0);
assert.deepEqual(hit(2),[false,false,false,false],'explicit pad RX remains respected');
assert.equal(e.web_ud_track_set(2,0,0,45,0),0);
assert.deepEqual(hit(2),[false,false,true,false]);
// No choke or global panic on switch: one-shot tail remains owned by original source.
cc(90,127);assert.ok(e.web_ud_track_busy(2),'existing voice continues');
assert.deepEqual(hit(1),[true,true,true,false]);
assert.deepEqual(saved(),base);
// Explicit saved RX change cancels just that track's override.
assert.equal(e.web_ud_track_rx(1,7),0);assert.deepEqual(rx(),[1,7,1,3]);
assert.deepEqual(saved(),[4,7,6,3]);
// Saving performance must not persist temporary overrides.
e.web_ud_probe_clear_voices();e.web_ud_snapshot_save();
assert.deepEqual(rx(),[1,7,1,3]);
e.web_ud_snapshot_load();assert.deepEqual(rx(),[4,7,6,3]);
assert.deepEqual(saved(),rx());
// Recall of a project restores stored channels and clears all overrides.
assert.equal(e.web_ud_capture_track(0,0,0),0);
assert.equal(e.web_ud_capture_project(0,0),0);
cc(88,127);cc(89,0);cc(90,0);assert.deepEqual(rx(),[1,2,2,3]);
assert.equal(e.web_ud_project_recall(0,0),0);
assert.deepEqual(rx(),[4,7,6,3]);
console.log('PASS: CC88–90 direct live RX on all transports, T4 isolated, pad RX preserved, tails retained, temporary overrides excluded from saves, project recall restores RX');
