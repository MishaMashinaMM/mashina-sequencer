import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;e._initialize();e.web_ud_init();
assert.equal(e.web_ud_set(0,0,2,10),0);
assert.equal(e.web_ud_set(0,1,2,19),0);
assert.equal(e.web_ud_get(0,1,1),0,'changing sound preserves disabled layer');
assert.equal(e.web_ud_set(0,1,1,1),0);
assert.equal(e.web_ud_set(0,0,5,-64),0);
assert.equal(e.web_ud_set(0,1,5,64),0);
assert.equal(e.web_ud_set(0,1,7,20),0);
assert.equal(e.web_ud_hit(36,100),2);
function block(){e.web_ud_render(128);return [e.web_out_l(),e.web_out_r()].map(p=>Array.from(new Float32Array(e.memory.buffer,p,128)).reduce((a,v)=>a+Math.abs(v),0));}
let a=block();assert.ok(a[0]>0);assert.equal(a[1],0);
let right=0;for(let i=0;i<20;i++)right+=block()[1];assert.ok(right>0);
e.web_ud_panic();assert.deepEqual(block(),[0,0]);
assert.ok(e.web_ud_set(16,0,1,1));assert.ok(e.web_ud_set(0,1,3,99));
assert.ok(readFileSync('build/emu/unified.html','utf8').includes('unified-worklet.js'));
// Every exposed control round-trips on each layer without changing its sibling.
e.web_ud_init();
for (const [model,fields] of [[10,[16,17,18,19,20,21,22,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44]],[15,[16,17,18,19,20,21,22,23,24,25]],[19,[16,17,18,19,20,21,22,23]],[20,[16,17,18,19,20,21,22,23]]]) {
  for(const j of [0,1])assert.equal(e.web_ud_set(0,j,2,model),0);
  for(const f of fields){
    const other=e.web_ud_get(0,1,f),old=e.web_ud_get(0,0,f);
    assert.ok(old>=0);const v=old===0?1:0;
    assert.equal(e.web_ud_set(0,0,f,v),0);
    assert.equal(e.web_ud_get(0,0,f),v);
    assert.equal(e.web_ud_get(0,1,f),other);
  }
}
assert.equal(e.web_ud_get(16,0,16),-1);
console.log('PASS: independent model synthesis control readback for both layers');
e.web_ud_kit_save();
const size=e.web_ud_kit_size();assert.equal(size,1164);
const buf=()=>new Uint8Array(e.memory.buffer,e.web_ud_kit_buffer(),size);
const saved=buf().slice();
e.web_ud_init();buf().set(saved);assert.equal(e.web_ud_kit_load(size),0);
e.web_ud_kit_save();assert.deepEqual(buf(),saved);
buf()[100]^=1;assert.notEqual(e.web_ud_kit_load(size),0);
e.web_ud_kit_save();assert.deepEqual(buf(),saved);
// New sound selections stop at BELL; other engine counts stay unchanged.
for(const [model,count] of [[10,8],[15,10],[19,12],[20,12],[21,16],[22,16]]){
  assert.equal(e.web_ud_set(0,0,2,model),0);
  assert.equal(e.web_ud_set(0,0,3,count-1),0);
  assert.notEqual(e.web_ud_set(0,0,3,count),0);
}
assert.ok(!readFileSync('build/emu/unified.html','utf8').includes('"Open hat 2"'));
console.log('PASS: eight DRUM-X sound choices; five other engines unchanged');
console.log('PASS: kit export/import and corrupt input protection');
console.log('PASS: unified WASM stereo audition, layer delay, panic, validated controls and packaged page');
