/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {DrumLibraryProtocol,RC,p14,p32,u14,pack7,crc32} from '../web/emu/drums-library-protocol.mjs';
import {emptySamples,stageSample,encodeSampleBank,decodeSampleBank,SAMPLE_RATES} from '../web/drums-sample-core.mjs';
const wasm=readFileSync('build/emu/felucca.wasm');
const CAP=392704;
const nor=e=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const SECTORS=[0x97000,0x98000,0x99000,0x9a000,0x9b000,0x9c000,0x9d000,0x9e000,0xdc000,0xdd000,0xde000,0xdf000,0xe5000,0xe6000,0xe7000,0x9f000,...Array.from({length:22},(_,i)=>0xb6000+4096*i),...Array.from({length:18},(_,i)=>0x81000+4096*i), ...Array.from({length:16},(_,i)=>0xa6000+4096*i),...Array.from({length:6},(_,i)=>0xd0000+4096*i),0xd8000,0xd9000,...Array.from({length:16},(_,i)=>0x71000+4096*i)];
async function boot(image){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;e._initialize();e.web_nor_erase();
 if(image)nor(e).set(image);e.web_boot();let now=0,link=1;
 const exchange=a=>{new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);const n=e.web_ud_wire_call(a.length,++now,link);return new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();};
 const c=new DrumLibraryProtocol(exchange);await c.connect();await c.sampleCapability();
 return {e,c,exchange,expire:()=>{now+=16000;},disconnect:()=>{link++;}};
}
function unchangedExcept(before,after,sectors){
 for(let off=0;off<before.length;off+=4096)if(!sectors.includes(off))
  assert.deepEqual(after.slice(off,off+4096),before.slice(off,off+4096),'unexpected write at '+off.toString(16));
}
const sample=(len,rate,name)=>({name,rate,pcm:Int8Array.from({length:len},(_,i)=>(i*17+13)%256-128)});
let slots=emptySamples();
for(let i=0;i<16;i++)slots=stageSample(slots,i,sample(i===15?CAP-15*301:301,SAMPLE_RATES[i%5],'HIT '+(i+1)));
const data=encodeSampleBank(slots,CAP);
assert.equal(data.length,393216);assert.deepEqual(decodeSampleBank(data,CAP),slots);
let x=await boot(),old=await x.c.readSampleBank(),original=nor(x.e).slice();
assert.equal(old.restart,false);
assert.equal(decodeSampleBank(old.data,CAP).filter(Boolean).length,0);
await assert.rejects(x.c.writeSampleBank(data,(old.fingerprint^1)>>>0),e=>e.code===RC.STALE);
assert.deepEqual(nor(x.e),original);
// A checksum-valid unsupported rate must fail before any sector is erased.
const invalid=data.slice(),dv=new DataView(invalid.buffer);dv.setUint32(28,44100,true);dv.setUint32(508,crc32(invalid.subarray(0,508)),true);
await assert.rejects(x.c.writeSampleBank(invalid,old.fingerprint),e=>e.code===RC.INVALID);
assert.deepEqual(nor(x.e),original);
const result=await x.c.writeSampleBank(data,old.fingerprint);
assert.deepEqual(decodeSampleBank(result.data,CAP),slots);assert.equal(result.restart,false);
assert.equal((await x.c.sampleCapability()).writable,true);
unchangedExcept(original,nor(x.e),SECTORS);
assert.equal(x.e.web_ud_smp_length(15),slots[15].pcm.length,'new bank activated without reboot');
const first=nor(x.e).slice();x=await boot(first);
assert.equal((await x.c.sampleCapability()).writable,true);
assert.equal(x.e.web_ud_smp_length(15),slots[15].pcm.length);
old=await x.c.readSampleBank();assert.deepEqual(decodeSampleBank(old.data,CAP),slots);
console.log('PASS: full-size 16-slot bank, >64 KiB offsets, five rates, stale/invalid metadata rejected, readback and live activation');
// Simulate torn erases and programs at each operation of a small single-bank upload.
let small=stageSample(emptySamples(),15,sample(600,8000,'REPLACEMENT'));
const smallData=encodeSampleBank(small,CAP);
for(let cut=0;cut<7;cut++)for(const torn of [0,127,256]){
 const q=await boot(first),prior=await q.c.readSampleBank();
 q.e.web_ud_flash_torn(cut,torn);
 try{await q.c.writeSampleBank(smallData,prior.fingerprint);}catch{}
 unchangedExcept(first,nor(q.e),SECTORS);
 const recovered=await boot(nor(q.e).slice()),r=await recovered.c.readSampleBank(),got=decodeSampleBank(r.data,CAP);
 assert.deepEqual(got,got[15]?.name==='HIT 16'?slots:got[15]?.name==='REPLACEMENT'?small:emptySamples());
}
// Interrupted transfer with no commit: timeout and changed USB link reject stale chunks.
for(const reason of ['timeout','link']){
 const q=await boot(first),prior=await q.c.readSampleBank();
 let r=q.exchange([10,...p32(prior.fingerprint),0x59]);assert.equal(r[1],0);let t=u14(r,2);
 assert.deepEqual(Array.from(q.exchange([13,...p14(t)])),[13,0,1]);
 assert.equal(q.e.web_ud_device_hit_pad(0,127),0,'panic blocks notes');
 for(let off=0;off<512;){const chunk=smallData.subarray(off,Math.min(off+112,512));r=q.exchange([11,...p14(t),...p32(off),chunk.length,...pack7(chunk)]);assert.equal(r[1],0);off+=chunk.length;}
 if(reason==='timeout')q.expire();else q.disconnect();
 assert.equal(q.exchange([11,...p14(t),...p32(512),1,...pack7(smallData.subarray(512,513))])[1],RC.SESSION);
 const recovered=await boot(nor(q.e).slice());assert.deepEqual(decodeSampleBank((await recovered.c.readSampleBank()).data,CAP),emptySamples());
}
const q=await boot(first),prior=await q.c.readSampleBank();
q.e.web_ud_device_hit_pad(0,127);
const second=await q.c.writeSampleBank(encodeSampleBank(stageSample(emptySamples(),15,sample(CAP,8000,'LONG')),CAP),prior.fingerprint);
assert.equal(decodeSampleBank(second.data,CAP)[15].pcm.length,CAP);
unchangedExcept(first,nor(q.e),SECTORS);
assert.equal(q.e.web_ud_smp_length(15),CAP,'full sample playable immediately');
const again=await boot(nor(q.e).slice());
assert.equal(again.e.web_ud_smp_length(15),CAP);
const read=await again.c.readSampleBank();
await again.c.writeSampleBank(encodeSampleBank(emptySamples(),CAP),read.fingerprint);
const cleared=await boot(nor(again.e).slice());
assert.deepEqual(decodeSampleBank((await cleared.c.readSampleBank()).data,CAP),emptySamples());
console.log('PASS: torn transfers yield old/new/empty bank only, timeout and link reset, full-size single sample, explicit clear, exact sector ownership');
