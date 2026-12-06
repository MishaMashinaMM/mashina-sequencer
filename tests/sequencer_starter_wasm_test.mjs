import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {decodeSampleBank} from '../web/drums-sample-core.mjs';
const wasm=readFileSync('build/emu/felucca.wasm');
const data=readFileSync('build/emu/starter-samples.bin');
const slots=decodeSampleBank(new Uint8Array(data),392704);
assert.equal(slots.filter(Boolean).length,16);
const collection=JSON.parse(readFileSync('build/emu/starter-samples.json'));
for(let i=0;i<16;i++){
 assert.equal(slots[i].name,collection.slots[i].name);
 assert.deepEqual(Buffer.from(slots[i].pcm.buffer),Buffer.from(collection.slots[i].pcm,'base64'));
}
async function boot(image){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;e._initialize();e.web_nor_erase();
 const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
 if(image)nor.set(image);else nor.set(data,0x71000);
 e.web_boot();return {e,nor};
}
let {e,nor}=await boot();
assert.equal(e.web_ud_library_read(0),0);assert.equal(e.web_ud_track_ref(0),1);
const record=new Uint8Array(e.memory.buffer,e.web_ud_library_entry(),1184);
assert.equal(new TextDecoder().decode(record.slice(4,15)),'STARTER KIT');
for(let i=1;i<8;i++)assert.equal(e.web_ud_library_read(i),3);
for(let p=0;p<16;p++){
 assert.equal(e.web_ud_smp_length(p),slots[p].pcm.length);
 assert.equal(e.web_ud_device_get(p,0,3),p);assert.equal(e.web_ud_device_get(p,1,1),0);
}
e.web_ud_init();
for(let p=0;p<16;p++){
 e.web_ud_panic();assert.equal(e.web_ud_hit_pad(p,100),1);
 let energy=0;for(let j=0;j<24;j++){e.web_ud_render(128);for(const x of new Float32Array(e.memory.buffer,e.web_out_l(),128))energy+=Math.abs(x);}
 assert.ok(energy>.1,'audible pad '+p);
}
const image=nor.slice();
({e,nor}=await boot(image));assert.equal(e.web_ud_library_read(0),0);assert.deepEqual(nor,image);
console.log('PASS: 16 original samples, exactly one editable starter kit, all pads audible and cold reboot preserves bank');
