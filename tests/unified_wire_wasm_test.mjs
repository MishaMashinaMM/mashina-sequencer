/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {DrumLibraryProtocol,KIND,RC,crc32,p14,p32,u14,pack7} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();
const nor=()=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
let now=0,link=1;
function exchange(a){new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);let n=e.web_ud_wire_call(a.length,++now,link);return new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();}
const c=new DrumLibraryProtocol(exchange);const cap=await c.connect();assert.equal(cap.user,16);assert.equal(cap.library,16);assert.equal(cap.ready,true);assert.deepEqual(await c.sampleCapability(),{slots:16,writable:true,capacity:228864});
const old=await c.read(KIND.CURRENT,0);assert.equal(old.data.length,5020);
const empty=await c.read(KIND.KIT,0);assert.ok(empty.data.every(x=>x===0));
const kit=new Uint8Array(1184);kit[0]=1;kit.set(new TextEncoder().encode('WIRE TEST'),4);kit.set(old.data.subarray(0,1164),20);
let result=await c.write(KIND.KIT,0,kit,empty.crc);assert.deepEqual(result.data,kit);
const project=new Uint8Array(380);project[0]=1;project.set(new TextEncoder().encode('P1:A'),8);
project.set([0xA0,30,0,19],148);
const blankProject=await c.read(KIND.PROJECT,0);const writtenProject=await c.write(KIND.PROJECT,0,project,blankProject.crc);
assert.deepEqual(writtenProject.data,project,'EQ extension round-trips through Web Library');
const badEQ=project.slice();badEQ[149]=31;
await assert.rejects(c.write(KIND.PROJECT,0,badEQ,writtenProject.crc),x=>x.code===RC.INVALID);
assert.deepEqual((await c.read(KIND.PROJECT,0)).data,project);
let pre=nor().slice();
const changed=kit.slice();changed[4]=88;
await assert.rejects(c.write(KIND.KIT,0,changed,result.crc),x=>x.code===RC.REFERENCED);
assert.deepEqual(nor(),pre);
result=await c.write(KIND.KIT,0,changed,result.crc,{allowReferenced:true});
assert.deepEqual(result.data,changed);
assert.equal(e.web_ud_project_recall(0,0),0);
assert.deepEqual([0,1,2,3].map(k=>e.web_ud_eq_test(k,-999)),[15,-15,4,0]);
const legacyProject=project.slice();legacyProject.fill(0,148,152);
await c.write(KIND.PROJECT,1,legacyProject,(await c.read(KIND.PROJECT,1)).crc);
assert.equal(e.web_ud_project_recall(0,1),0);
assert.deepEqual([0,1,2,3].map(k=>e.web_ud_eq_test(k,-999)),[0,0,0,1],'older sections recall flat EQ');
console.log('PASS: JS protocol client with real firmware dispatcher, kit and project write/readback, protected references');
pre=nor().slice();
await assert.rejects(c.write(KIND.KIT,0,kit,empty.crc,{allowReferenced:true}),x=>x.code===RC.STALE);
assert.deepEqual(nor(),pre);
const stage=(data,expected=crc32(changed))=>{let r=exchange([3,1,0,1,...p32(expected),...p32(crc32(data))]);assert.equal(r[1],0);return u14(r,2);};
let t=stage(kit);
assert.equal(exchange([4,...p14(t),...p14(112),112,...pack7(kit.subarray(112,224))])[1],RC.INVALID);
assert.equal(exchange([5,...p14(t),0x59])[1],RC.SESSION);
assert.deepEqual(nor(),pre);
t=stage(kit);assert.equal(exchange([5,...p14(t),0x59])[1],RC.CRC);
assert.deepEqual(nor(),pre);
t=stage(kit);now+=16000;assert.equal(exchange([4,...p14(t),0,0,112,...pack7(kit.subarray(0,112))])[1],RC.SESSION);
t=stage(kit);link++;assert.equal(exchange([5,...p14(t),0x59])[1],RC.SESSION);
assert.deepEqual(nor(),pre);
// Simulate target change after prepare, before commit.
t=stage(kit);
for(let off=0;off<kit.length;){const a=kit.subarray(off,off+112);assert.equal(exchange([4,...p14(t),...p14(off),a.length,...pack7(a)])[1],0);off+=a.length;}
const alternate=changed.slice();alternate[5]=89;
new Uint8Array(e.memory.buffer,e.web_ud_library_entry(),1184).set(alternate);
assert.equal(e.web_ud_library_write(0,1),0);
pre=nor().slice();assert.equal(exchange([5,...p14(t),0x59])[1],RC.STALE);assert.deepEqual(nor(),pre);
console.log('PASS: stale prepare/commit, missing/out-of-order chunks, timeout and USB reset invalidate staged writes');
// Current performance update affects runtime only and verifies exact data.
e.web_ud_track_set(3,0,0,12,83);e.web_ud_track_rx(3,7);e.web_ud_device_set(0,0,12,71);e.web_ud_device_set(0,0,45,16);e.web_ud_device_set(0,0,46,7);const next=await c.read(KIND.CURRENT,0);
e.web_ud_track_set(3,0,0,12,0);e.web_ud_track_rx(3,1);e.web_ud_device_set(0,0,12,0);e.web_ud_device_set(0,0,45,0);e.web_ud_device_set(0,0,46,0);const prior=await c.read(KIND.CURRENT,0);pre=nor().slice();
await c.write(KIND.CURRENT,0,next.data,prior.crc);
assert.equal(e.web_ud_track_get(3,0,0,12),83);assert.equal(e.web_ud_glo_state(3,3,0),7);assert.equal(e.web_ud_device_get(0,0,12),71);assert.equal(e.web_ud_device_get(0,0,45),16);assert.equal(e.web_ud_device_get(0,0,46),7);assert.deepEqual(nor(),pre);
// Snapshot read survives a current kit change mid-transfer, CRC must match original.
const snap=exchange([1,0,0]),token=u14(snap,2);
e.web_ud_device_set(0,0,12,42);
const part=exchange([2,...p14(token),0,0,112]);assert.equal(part[1],0);
assert.deepEqual(Array.from(part.slice(7)),pack7(next.data.subarray(0,112)));
assert.equal(exchange([6,...p14(token)])[1],0);
console.log('PASS: atomic complete-performance snapshot, verified RAM restore without flash writes');

// The wire API itself must enforce live-reference protection even if a
// remote caller bypasses the browser's preflight. Panel ERASE is separate.
const k2=(await c.read(KIND.KIT,2));await c.write(KIND.KIT,2,kit,k2.crc);
assert.equal(e.web_ud_library_recall(2),0);
const occupied=await c.read(KIND.KIT,2),beforeDelete=nor().slice();
await assert.rejects(c.write(KIND.KIT,2,new Uint8Array(1184),occupied.crc),x=>x.code===RC.REFERENCED);
assert.deepEqual(nor(),beforeDelete);
assert.equal(e.web_ud_library_recall(16),0);
await c.write(KIND.KIT,2,new Uint8Array(1184),occupied.crc);
assert.ok((await c.read(KIND.KIT,2)).data.every(x=>!x));
console.log('PASS: remote delete protects live kit associations independently of browser checks');
