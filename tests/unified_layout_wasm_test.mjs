/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
const nor=e=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
async function boot(flash,fail=-1,jedec=0x856014){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(flash)nor(e).set(flash);
 e.web_flash_jedec_set(jedec);e.web_ud_flash_fail_after(fail);e.web_boot();return e;
}
const blank=new Uint8Array(0x100000).fill(255);
const legacy=blank.slice();
// Representative occupied legacy sectors, including stock/old settings,
// OTA, reserved areas and current-kit storage. Only active owned sectors reset.
for(const a of [0x97000,0x9f000,0xa0000,0xa1000,0xb5000,0xcb000,0xcc000,0xd0000,0xd1000,0xd5000,0xd6000,0xd7000,0xd8000,0xd9000,0xda000,0xdb000,0xdc000,0xe0000,0xe5000,0xe7000,0xfc000,0xfd000,0xfe000])legacy[a+333]=0x42;
const fresh=await boot(legacy);
assert.equal(fresh.web_ud_layout_ready(),1);
for(const a of [0xa0000,0xa1000,0xb5000,0xcc000,0xcd000,0xce000,0xcf000,0xd0000,0xd1000,0xd2000,0xd3000,0xd4000,0xd5000,0xd8000,0xd9000,0xda000,0xdb000,0xfc000,0xfd000])assert.ok(nor(fresh).slice(a,a+4096).every(v=>v===255));
for(const [lo,hi] of [[0,0xa0000],[0xb6000,0xcc000],[0xdc000,0xfc000],[0xfe000,0x100000]])assert.deepEqual(nor(fresh).slice(lo,hi),legacy.slice(lo,hi));
assert.equal(new TextDecoder().decode(nor(fresh).slice(0xd6000,0xd6004)),'UDM1');
assert.equal(new TextDecoder().decode(nor(fresh).slice(0xd7000,0xd7004)),'UDM1');
console.log('PASS: clean transition formats only exact owned sectors; settings/BLE and current kit reset; reserve, loader and OTA untouched');
// Legacy write paths must be blocked even after initialization.
const pre=nor(fresh).slice();
for(const a of [0x97000,0xa0000,0xc0000,0xcc000,0xd6000,0xd8000,0xdc000,0xe5000,0xfe000])assert.notEqual(fresh.web_ud_legacy_write(a),0);
assert.notEqual(fresh.web_ud_legacy_mprs(),0);assert.notEqual(fresh.web_ud_legacy_lib(),0);
assert.deepEqual(nor(fresh),pre);
console.log('PASS: legacy storage cannot overwrite new layout or reserved sectors');
// Store a complete kit; subsequent boot preserves every byte.
fresh.web_ud_device_set(0,0,12,71);fresh.web_ud_device_set(0,0,45,5);fresh.web_ud_device_set(0,0,46,3);fresh.web_ud_device_kit_save();
const entry=new Uint8Array(fresh.memory.buffer,fresh.web_ud_library_entry(),1184);
entry.fill(0);entry[0]=1;entry.set(new TextEncoder().encode('KEEP'),4);
entry.set(new Uint8Array(fresh.memory.buffer,fresh.web_ud_kit_buffer(),fresh.web_ud_kit_size()),20);
assert.equal(fresh.web_ud_library_write(0,0),0);
const saved=nor(fresh).slice(),updated=await boot(saved);
assert.equal(updated.web_ud_layout_ready(),1);assert.deepEqual(nor(updated),saved);
assert.equal(updated.web_ud_library_recall(0),0);assert.equal(updated.web_ud_device_get(0,0,12),71);assert.equal(updated.web_ud_device_get(0,0,45),5);assert.equal(updated.web_ud_device_get(0,0,46),3);
// One matching marker is sufficient. Both missing or incompatible means
// a clean installation, even when valid-looking kit data exists.
const one=saved.slice();one[0xd6000]^=1;
const fallback=await boot(one);
assert.equal(fallback.web_ud_layout_ready(),1);assert.deepEqual(nor(fallback),one);
const both=saved.slice();both.fill(255,0xd6000,0xd8000);
const reset=await boot(both);
assert.equal(reset.web_ud_layout_ready(),1);
assert.equal(reset.web_ud_library_read(0),3);
const mixed=both.slice();mixed[0xa2000+1024]=0x55;
const clean=await boot(mixed);assert.equal(clean.web_ud_layout_ready(),1);
assert.equal(clean.web_ud_library_read(0),3);
assert.equal(clean.web_ud_library_read(3),3);
// A checksum-valid but incompatible marker version must not be treated
// as the same layout just because the bank geometry is unchanged.
function crc32(a){let c=0xffffffff;for(const b of a){c^=b;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
const newer=saved.slice(),dv=new DataView(newer.buffer);
const markerVersion=dv.getUint32(0xd6000+4,true);
assert.equal(markerVersion,8,'sequencer fork storage ABI');
for(const a of [0xd6000,0xd7000]){dv.setUint32(a+4,markerVersion-1,true);dv.setUint32(a+24,crc32(newer.subarray(a,a+24)),true);}
const incompatible=await boot(newer);
assert.equal(incompatible.web_ud_layout_ready(),1);
assert.equal(incompatible.web_ud_library_read(0),3);
console.log('PASS: compatible update preserves data; missing or incompatible markers reset all active owned records');
// Interrupt each erase/commit in a legacy initialization. Restart from
// actual partial NOR; current kit/settings reset, reserve untouched.
for(let n=0;n<19;n++){
 const interrupted=await boot(legacy,n);
 const image=nor(interrupted).slice();
 const recovered=await boot(image);
 assert.equal(recovered.web_ud_layout_ready(),1,'reboot after '+n);
 assert.ok(nor(recovered).slice(0xda000,0xdc000).every(v=>v===255));
 assert.ok(nor(recovered).slice(0xfc000,0xfe000).every(v=>v===255));
 assert.deepEqual(nor(recovered).slice(0xdc000,0xfc000),legacy.slice(0xdc000,0xfc000));
 assert.ok(nor(recovered).slice(0xd2000,0xd6000).every(v=>v===255));
 assert.equal(recovered.web_ud_library_read(0),3);
}
console.log('PASS: interrupted initialization resumes safely at injected write boundaries');

/* Same physical storage geometry and format on both known 1 MiB parts.
 * This mocks JEDEC recognition, not electrical SPI timing. */
const uc=await boot(saved,-1,0xB36014);
assert.equal(uc.web_ud_layout_ready(),1);
assert.deepEqual(nor(uc),saved,'compatible UC25HQ80 boot preserves bytes');
assert.equal(uc.web_ud_library_recall(0),0);
assert.equal(uc.web_ud_device_get(0,0,12),71);
uc.web_ud_device_set(0,0,12,55);
uc.web_ud_device_kit_save();
const uentry=new Uint8Array(uc.memory.buffer,uc.web_ud_library_entry(),1184);
uentry.set(new Uint8Array(uc.memory.buffer,uc.web_ud_kit_buffer(),uc.web_ud_kit_size()),20);
assert.equal(uc.web_ud_library_write(0,0),0);
const ucReboot=await boot(nor(uc).slice(),-1,0xB36014);
assert.equal(ucReboot.web_ud_library_recall(0),0);
assert.equal(ucReboot.web_ud_device_get(0,0,12),55);
const ucFresh=await boot(legacy,-1,0xB36014);
assert.equal(ucFresh.web_ud_layout_ready(),1);
assert.deepEqual(nor(ucFresh),nor(await boot(legacy)),'same initialized layout for both parts');
for(const id of [0,0xffffff,0xB36015,0xEF4014]){
 const unsupported=await boot(saved,-1,id);
 assert.equal(unsupported.web_ud_layout_ready(),0);
 assert.equal(unsupported.web_flash_writes_count(),0);
 assert.notEqual(unsupported.web_ud_library_write(0,0),0);
 assert.deepEqual(nor(unsupported),saved);
}
console.log('PASS: both known JEDEC IDs, new-chip cold boot and persistence, unknown flash safely locked');
