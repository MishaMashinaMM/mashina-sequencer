/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
async function boot(snapshot){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(snapshot)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(snapshot);
 e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();return e;
}
let e=await boot();
const s=f=>e.web_sq_sync_state(f),running=()=>e.web_sq_test_state(0),step=()=>e.web_sq_test_state(1);
function collect(){let a=[],p;while(p=e.web_sq_usb_pop())a.push([(p>>>8)&255,(p>>>16)&127,(p>>>24)&127]);return a;}
let events=[];
function render(n){while(n>0){const a=Math.min(128,n);e.web_render(a);events.push(...collect());n-=a;}}
function settle(){render(4096);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function clock(src,st=0xf8){assert.equal(e.web_ud_device_midi(src,st,0,0),1);}
function pulse(src,frames=919){clock(src);render(frames);}
function snapshot(){return Uint8Array.from(new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()));}
e.web_sq_usb_connected(1);
press(5);turn(0,8);assert.equal(e.web_sq_live_state(9),8);
turn(4,1);turn(6,1);assert.equal(s(1),1);assert.equal(s(3),1);
turn(0,1);assert.equal(e.web_sq_live_state(9),9);
turn(3,1);turn(5,-1);assert.equal(s(4),1);assert.equal(s(5),10);assert.equal(s(6),0);
press(7);assert.equal(e.web_sq_store_result(),0);
e=await boot(snapshot());assert.equal(s(1),1);assert.equal(s(3),1);assert.equal(s(4),1);assert.equal(s(6),0);e.web_sq_usb_connected(1);
assert.equal(e.web_sq_test_hit(0,0,0,87,0,0,0),1);
assert.equal(e.web_sq_test_hit(0,1,0,99,0,0,0),1);
press(9);events=[];e.web_sq_test_start(0);render(44100);
assert.equal(running(),1);
const rt=events.filter(x=>x[0]===0xfa||x[0]===0xf8);
assert.equal(rt[0][0],0xfa);assert.equal(rt[1][0],0xf8);
const count=rt.filter(x=>x[0]===0xf8).length;
assert.ok(count>=47&&count<=49,'120 BPM one second pulse count '+count);
assert.ok(events.some(x=>x[0]===0x99&&x[2]===87),'pad hit velocity');assert.ok(events.some(x=>x[0]===0x99&&x[2]===99),'second simultaneous hit');
for(const on of events.filter(x=>x[0]===0x99))assert.ok(events.some(x=>x[0]===0x89&&x[1]===on[1]),'note off');
assert.equal(e.web_sq_test_state(2),0,'local audio disabled');
events=[];e.web_sq_test_stop();render(1024);assert.ok(events.some(x=>x[0]===0xfc));
press(5);turn(0,8);turn(3,1);assert.equal(s(0),1);
press(9);events=[];clock(2,0xfa);render(512);assert.equal(running(),0,'wrong transport source');
clock(1,0xfa);render(128);assert.equal(running(),1);assert.equal(s(8),1);
pulse(1);assert.equal(s(8),0);assert.equal(step(),0);
for(let j=0;j<5;j++)pulse(1);assert.equal(step(),0,'five additional pulses do not cross a sixteenth');
pulse(1);assert.equal(step(),1);
for(let j=0;j<6;j++)pulse(1);assert.equal(step(),2);
assert.ok(Math.abs(s(10)-120)<=4,'tempo estimate '+s(10));
assert.equal(events.filter(x=>x[0]>=0xf8).length,0,'no external-clock echo');
clock(1,0xfc);render(256);assert.equal(s(9),1);
const elapsed=s(11);
for(let j=0;j<8;j++)pulse(1);assert.equal(s(11),elapsed,'paused position stable');
clock(1,0xfb);pulse(1);assert.equal(s(9),0);assert.equal(s(8),0);pulse(1);assert.ok(s(11)>elapsed);
render(23000);assert.equal(running(),0,'clock-loss stop');
press(5);turn(0,8);turn(3,3);assert.equal(s(0),4);
press(9);clock(4,0xfa);pulse(4);assert.equal(running(),1);assert.equal(s(8),0);
e.web_ud_device_midi(4,0,0,0);render(256);assert.equal(running(),0,'BLE clock disconnect');
console.log('PASS: MIDI settings persist, USB clock and transport, mapped simultaneous notes with note-offs, local mute, source filtering, 6-pulse grid, external stop/continue, clock loss and BLE disconnect');
