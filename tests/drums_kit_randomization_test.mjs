/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{});
const e=instance.exports;e._initialize();e.web_nor_erase();e.web_boot();
const run=(n=4)=>{for(let i=0;i<n;i++)e.web_render(128);};
run(900);
const get=(t,p,j,f)=>e.web_ud_track_get(t,p,j,f);
const set=(t,p,j,f,v)=>assert.equal(e.web_ud_track_set(t,p,j,f,v),0);
const fields=[...Array.from({length:45},(_,i)=>i),...Array.from({length:18},(_,i)=>45+i)];
const snap=t=>Array.from({length:16},(_,p)=>[0,1].map(j=>fields.map(f=>get(t,p,j,f))));
const all=()=>[0,1,2,3].map(snap);
const command=(t,cc,source=1,release=true)=>{
 assert.ok(e.web_ud_device_midi(source,0xbc+t,cc,127));run();
 if(release){assert.ok(e.web_ud_device_midi(source,0xbc+t,cc,0));run();}
};
// Use actual factory engines to discover model IDs, avoiding stale magic values.
const models=[];
for(const i of [0,1,3,4,5]){assert.equal(e.web_ud_library_recall(16+i),0);models.push(get(0,0,0,2));}
assert.deepEqual(models,[10,15,20,21,22]);
models.push(23);
for(let t=0;t<4;t++)for(let p=0;p<16;p++)for(let j=0;j<2;j++){
 set(t,p,j,2,models[(p+j)%6]);set(t,p,j,3,0);
 set(t,p,j,11,p===15?0:1);set(t,p,j,1,j===1&&p===14?0:1);
 // put eligible bytes at center, protecting pitch, selectors and other fields
 let m=models.indexOf(get(t,p,j,2)),n=m===0?7:m===1?10:m===5?0:8;
 for(let f=16;f<16+n;f++)set(t,p,j,f,64);
 set(t,p,j,5,j?25:-25);set(t,p,j,6,3);set(t,p,j,12,17);
}
const base=all();
const eligible=(m)=>m===0?[16,18,19,20,21]:m===1?[18,19,20,21,23,24,25]:m===2?[17,18,19,20,21,22,23]:m===3||m===4?[17,18,19,20,21,23]:[];
function verify(t,heavy){
 let s=snap(t),changed=0;
 for(let p=0;p<16;p++)for(let j=0;j<2;j++){
  const a=base[t][p][j],b=s[p][j],m=models.indexOf(a[2]),on=a[1]&&a[11]&&m!==5;
  let n=0;
  for(let f=0;f<fields.length;f++)if(a[f]!==b[f]){
   assert.ok(on&&eligible(m).includes(f),'protected field '+[t,p,j,m,f]);
   let delta=Math.abs(a[f]-b[f]);assert.ok(delta>=(heavy?39:13)&&delta<=(heavy?76:38),'range '+delta);
   n++;changed++;
  }
  if(on)assert.equal(n,heavy?4:2,'each eligible layer');
  else assert.equal(n,0);
 }
 assert.ok(changed);
}
for(let t=0;t<3;t++){
 let before=all();
 command(t,85,t+1);verify(t,false);
 for(let x=0;x<4;x++)if(x!==t)assert.deepEqual(snap(x),before[x]);
 const first=snap(t);command(t,85,t+1);verify(t,false);assert.notDeepEqual(snap(t),first);
 command(t,86,t+1);verify(t,true);
 command(t,87,t+1);assert.deepEqual(snap(t),base[t]);assert.equal(e.web_ud_random_mask(t),0);
}
command(3,86,4);assert.deepEqual(all(),base,'CH16 ignored; T4 unchanged');
assert.ok(e.web_ud_device_midi(4,0xb0,85,127));run();assert.deepEqual(all(),base,'ordinary CH1 ignored');
command(2,85,4,false);const held=snap(2);command(2,85,4,false);assert.deepEqual(snap(2),held,'duplicate high suppressed');
command(2,87,4);assert.deepEqual(snap(2),base[2]);
console.log('PASS: CC85/86/87 on CH13–15 over USB/TRS/BLE1/BLE2; track isolation, protected fields, ranges, non-cumulative and debounce');
// Manual edit in an active variation remains after restore; other randomized values do not.
command(0,86);set(0,0,0,18,47);set(0,0,0,5,11);command(0,87);
let manual=structuredClone(base[0]);manual[0][0][18]=47;manual[0][0][5]=11;assert.deepEqual(snap(0),manual);
command(0,86);set(0,0,0,2,23);set(0,0,0,3,5);command(0,87);
assert.equal(get(0,0,0,2),23);assert.equal(get(0,0,0,3),5);
console.log('PASS: manual edits and sound replacement survive reset');
// Snapshot excludes temporary variation. USER save explicitly captures it.
assert.equal(e.web_ud_library_recall(16),0);const original=snap(0);
command(0,86);const varied=snap(0);assert.notDeepEqual(varied,original);
e.web_ud_snapshot_save();assert.deepEqual(snap(0),varied,'snapshot does not alter live kit');
e.web_ud_snapshot_load();assert.deepEqual(snap(0),original);assert.equal(e.web_ud_random_mask(0),0);
command(0,86);const saved=snap(0);
assert.equal(e.web_ud_capture_track(0,0,0),0);assert.equal(e.web_ud_random_mask(0),0);
command(0,87);assert.deepEqual(snap(0),saved);
command(0,85);assert.equal(e.web_ud_library_recall(0),0);assert.deepEqual(snap(0),saved);command(0,87);assert.deepEqual(snap(0),saved);
console.log('PASS: baseline performance snapshots, deliberate USER save and kit recall');
