/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {crc32} from '../web/emu/drums-library-protocol.mjs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
const pcm=Uint8Array.from({length:10000},(_,i)=>Math.round(Math.sin(i*.14)*90)&255);
const h=new Uint8Array(512),d=new DataView(h.buffer);
h.set(new TextEncoder().encode('SMP3'));d.setUint32(4,3,true);d.setUint32(8,1,true);d.setUint32(12,pcm.length,true);d.setUint32(16,crc32(pcm),true);d.setUint32(24,pcm.length,true);d.setUint32(28,22050,true);h.set(new TextEncoder().encode('TEST PCM'),32);d.setUint32(508,crc32(h.subarray(0,508)),true);
nor.set(h,0x71000);nor.set(pcm,0x71200);assert.equal(e.web_ud_smp_reload(),pcm.length);
assert.equal(e.web_sq_test_hit(0,0,0,128,0,0,1),1);
assert.equal(e.web_sq_test_hit(0,0,1,90,-25,7,1),1);
e.web_sq_test_start(0);e.web_render(1024);assert.equal(e.web_sq_test_state(2),1);
for(let j=0;j<30;j++)e.web_render(512);
assert.ok(e.web_sq_test_state(2)>=2);assert.equal(e.web_sq_test_state(0),1);
e.web_sq_test_stop();assert.equal(e.web_sq_test_state(0),0);
console.log('PASS: RAM sequencer first hit, timing-offset hit and stop');

// Song with two count-in patterns, 2 passes of 2+3 repeats.
for(const probability of [0,100]){
 e.web_sq_test_song(probability);assert.equal(e.web_sq_test_state(3),2);
 for(let j=0;j<150&&e.web_sq_test_state(0);j++)e.web_render(512);
 assert.equal(e.web_sq_test_state(0),0);
 assert.equal(e.web_sq_test_state(2),probability?6:12);
}
e.web_sq_test_rec(1);e.web_sq_test_start(0);
e.web_ud_device_midi(1,0x90,36,72);e.web_render(1024);
assert.equal(e.web_sq_test_get(0,0,0,0),72);
assert.equal(e.web_sq_test_get(0,0,0,1),0);
assert.equal(e.web_sq_test_get(0,0,0,3),2);
e.web_sq_test_stop();e.web_sq_test_rec(0);
console.log('PASS: finite song repetitions, count-in, randomized arrangement and MIDI capture');
// Real physical panel handlers and framebuffer snapshots, not a parallel mock UI.
import {mkdirSync,writeFileSync} from 'node:fs';
mkdirSync('build/emu/screens',{recursive:true});
function settle(){for(let i=0;i<8;i++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function shot(name){
 const pix=new Uint16Array(e.memory.buffer,e.web_screen(),240*240),rgb=new Uint8Array(240*240*3);
 for(let i=0;i<pix.length;i++){const v=pix[i];rgb[i*3]=Math.round(((v>>11)&31)*255/31);rgb[i*3+1]=Math.round(((v>>5)&63)*255/63);rgb[i*3+2]=Math.round((v&31)*255/31);}
 writeFileSync('build/emu/screens/'+name+'.ppm',Buffer.concat([Buffer.from('P6\n240 240\n255\n'),Buffer.from(rgb)]));
}
press(9);assert.equal(e.web_ud_ui_state(0),12);
e.web_sq_test_hit(0,0,0,127,0,0,0);
const velocity=()=>e.web_sq_test_get(0,0,0,0);
turn(3,1);assert.equal(velocity(),0);
turn(3,1);assert.equal(velocity(),128);
turn(3,1);assert.equal(velocity(),1);
turn(3,-1);assert.equal(velocity(),128);
turn(3,-1);assert.equal(velocity(),0);
turn(3,-1);assert.equal(velocity(),127);
e.web_sq_test_hit(0,0,0,99,0,0,0);
turn(3,1);assert.equal(velocity(),100);
turn(3,1);assert.equal(velocity(),101);
e.web_sq_test_hit(0,0,0,0,0,0,0);
turn(3,20);assert.equal(velocity(),128,'fast turn cannot skip ON');
turn(3,1);assert.equal(velocity(),1);
console.log('PASS: OFF -> ON -> 1..127 velocity ring, both directions and fast turn');
const footerPixel=()=>new Uint16Array(e.memory.buffer,e.web_screen(),240*240)[224*240+4];
const seqFooter=footerPixel();assert.notEqual(seqFooter,0);
function headerHintY(){
 const pix=new Uint16Array(e.memory.buffer,e.web_screen(),240*240);
 for(let y=14;y<27;y++)for(let x=3;x<237;x++)if(pix[y*240+x]!==pix[y*240])return y;
 return -1;
}
const seqHintY=headerHintY();assert.ok(seqHintY>=18);
shot('01-seq');press(4);assert.equal(e.web_ud_ui_state(0),4);assert.equal(footerPixel(),seqFooter);assert.equal(headerHintY(),seqHintY);shot('02-edit');
press(3);assert.equal(e.web_ud_ui_state(0),8);assert.equal(headerHintY(),seqHintY);shot('03-arrangement');
for(let page=1;page<4;page++){turn(0,1);assert.equal(e.web_sq_test_state(4),page);assert.equal(footerPixel(),seqFooter);assert.equal(headerHintY(),seqHintY);shot('0'+(3+page)+'-song');}
press(5);assert.equal(e.web_ud_ui_state(0),6);turn(6,-20);assert.ok(e.web_sq_test_djf()<0);shot('07-mixer');
press(2);assert.equal(e.web_ud_ui_state(0),0);shot('08-env-map');
for(const page of [1,2,7]){turn(0,1);assert.equal(e.web_ud_ui_state(0),page);}
press(5);turn(0,7);assert.equal(e.web_sq_live_state(9),7);assert.equal(e.web_sq_live_state(10),1);shot('09-macros');turn(0,-1);assert.equal(e.web_sq_live_state(9),6);assert.equal(e.web_sq_live_state(10),0);turn(0,-6);
press(9);turn(0,3);assert.equal(e.web_sq_live_state(8),3);
press(7);turn(4,2);press(13);settle();assert.equal(e.web_sq_store_result(),0);assert.equal(e.web_sq_live_state(8),0);
press(2);press(7);assert.equal(e.web_ud_ui_state(0),5);assert.equal(e.web_sq_live_state(11),0);shot('10-save');turn(0,1);assert.equal(e.web_sq_live_state(11),1);turn(0,1);assert.equal(e.web_sq_live_state(11),1);
// Real song transport uses the assigned saved kit, not the direct runtime probe.
assert.equal(e.web_ud_capture_track(0,0,1),0);press(3);assert.equal(e.web_ud_ui_state(0),8);
function tap(b){e.web_buttons(1<<b);e.web_render(512);e.web_buttons(0);e.web_render(512);}
tap(10);assert.equal(e.web_sq_test_state(0),1);tap(10);assert.equal(e.web_sq_test_state(0),0);
press(1);assert.equal(e.web_ud_ui_state(0),14);turn(3,1);assert.equal(e.web_sq_live_state(14),1);turn(1,1);turn(3,2);assert.equal(e.web_sq_live_state(14),2);shot('11-live-patterns');
// Pixel-level layout regression: row 8 and row 16 are visible without scrolling.
const pixel=(x,y)=>new Uint16Array(e.memory.buffer,e.web_screen(),240*240)[y*240+x];
for(let y=16;y<26;y++)for(let x=3;x<237;x++)assert.equal(pixel(x,y),pixel(0,y),'SEL redundant selected name removed');
turn(1,6);assert.equal(e.web_sq_live_state(5),7);
const selectedLeft=pixel(114,26+10+7*17+1);
turn(1,8);assert.equal(e.web_sq_live_state(5),15);
assert.equal(pixel(233,26+10+7*17+1),selectedLeft);
assert.notEqual(pixel(114,26+10+7*17+1),selectedLeft);
shot('11b-live-patterns-slot16');
turn(1,-14);assert.equal(e.web_sq_live_state(5),1);

turn(0,1);assert.equal(e.web_sq_live_state(4),1);shot('12-live-settings');turn(0,1);assert.equal(e.web_sq_live_state(4),2);shot('13-live-midi-map');
e.web_buttons(1<<1);for(let j=0;j<40;j++)e.web_render(1024);e.web_buttons(0);settle();assert.equal(e.web_sq_live_state(0),1);assert.equal(e.web_sq_test_state(0),0);
// Both local white keys and MIDI use the same launcher. Black keys do not.
e.web_keys(1<<1);e.web_render(1024);e.web_keys(0);e.web_render(1024);assert.equal(e.web_sq_test_state(0),0);
e.web_keys(1<<0);e.web_render(1024);e.web_keys(0);e.web_render(1024);assert.equal(e.web_sq_test_state(0),1);assert.equal(e.web_sq_live_state(2),0);assert.equal(e.web_sq_live_state(17),1);
for(let j=0;j<100&&e.web_sq_live_state(17)<2;j++)e.web_render(128);
assert.equal(e.web_sq_live_state(17),2);shot('14a-live-repeat2');
e.web_ud_device_midi(1,0x9f,37,100);e.web_render(256);assert.equal(e.web_sq_live_state(3),1);assert.equal(e.web_sq_live_state(2),0);
e.web_ud_device_midi(1,0x9f,36,100);e.web_render(256);assert.equal(e.web_sq_live_state(3),255);
e.web_ud_device_midi(1,0x9f,37,100);e.web_render(256);assert.equal(e.web_sq_live_state(3),1);shot('14-live-active');
for(let j=0;j<30&&e.web_sq_live_state(2)!==1;j++)e.web_render(512);assert.equal(e.web_sq_live_state(2),1);assert.equal(e.web_sq_live_state(17),1);shot('14b-live-reset');
// Stop request waits for the current pattern boundary and clears queued changes.
e.web_ud_device_midi(1,0x9f,36,100);e.web_render(256);assert.equal(e.web_sq_live_state(3),0);
e.web_buttons(1<<1);e.web_render(256);e.web_buttons(0);e.web_render(256);assert.equal(e.web_sq_live_state(1),1);assert.equal(e.web_sq_test_state(0),1);assert.equal(e.web_sq_live_state(3),255);
for(let j=0;j<40&&e.web_sq_live_state(0);j++)e.web_render(512);assert.equal(e.web_sq_live_state(0),0);assert.equal(e.web_sq_test_state(0),0);
// Add enough song entries to exercise all ten visible rows.
press(3);turn(0,-4);assert.equal(e.web_sq_test_state(4),0);turn(1,-24);
for(let j=0;j<10;j++)press(13);
assert.ok(e.web_sq_live_state(12)>=10);turn(1,9);
assert.equal(pixel(230,41+9*16+1),seqFooter,'tenth arrangement row visible and selected');shot('15-arrangement-ten-rows');
console.log('PASS: live repetition counter and ten-row arrangement');
console.log('PASS: four ENV pages, GLO macro return, merged SAVE, step cursor reset, live physical/MIDI launch and boundary stop');
console.log('PASS: physical panel navigation, velocity wrap and global DJ filter');

// Playback follow: actual source entry (including random choices), not
// logical position or pattern ID. Count-in must not highlight any row.
function rowColor(row){return pixel(230,41+row*16+1);}
function highlighted(){return Array.from({length:10},(_,j)=>j).filter(j=>rowColor(j)===seqFooter);}
function advanceRow(){const old=e.web_sq_test_state(6),pat=e.web_sq_test_play_row();for(let j=0;j<300;j++){e.web_render(256);if(!e.web_sq_test_state(0)||e.web_sq_test_state(6)!==old||e.web_sq_test_play_row()!==pat)return;}throw Error('row did not advance');}
e.web_sq_test_follow_setup(0,1);tap(10);assert.equal(e.web_sq_test_state(0),1);settle();assert.equal(e.web_sq_test_play_row(),255);assert.deepEqual(highlighted(),[]);
advanceRow();settle();assert.equal(e.web_sq_test_play_row(),0);assert.deepEqual(highlighted(),[0]);
for(let j=1;j<12;j++){advanceRow();settle();assert.equal(e.web_sq_test_play_row(),j);assert.deepEqual(highlighted(),[Math.min(j,9)]);}
shot('16-song-follow-scroll');advanceRow();settle();assert.equal(e.web_sq_test_state(0),0);assert.deepEqual(highlighted(),[2]);
e.web_sq_test_follow_setup(100,0);tap(10);settle();assert.equal(e.web_sq_test_play_row(),0);
let randomized=false;
for(let j=1;j<8;j++){advanceRow();settle();const row=e.web_sq_test_play_row();assert.deepEqual(highlighted(),[Math.min(row,9)]);assert.equal(e.web_sq_test_state(3),row===1?0:row%2);if(row!==e.web_sq_test_state(6))randomized=true;}
assert.ok(randomized,'random source row differs from logical row');tap(10);settle();assert.deepEqual(highlighted(),[2]);
console.log('PASS: song playback follows actual arrangement rows, count-in, duplicate patterns, auto-scroll, random choices and edit cursor restoration');

// 32-step panel, hidden hits, actual encoded duplicate, recording and playback.
press(9);turn(2,-20);assert.equal(e.web_sq_live_state(13),0);turn(1,-20);turn(0,-40);
press(4);turn(3,32);assert.equal(e.web_sq_test_length(0),32);press(9);
turn(0,15);assert.equal(e.web_sq_live_state(8),15);shot('17-seq-first-half');
turn(0,1);assert.equal(e.web_sq_live_state(8),16);shot('18-seq-second-half');
assert.equal(e.web_sq_test_hit(0,0,16,0,0,0,0),1);turn(3,1);
assert.equal(e.web_sq_test_get(0,0,16,0),128);turn(0,15);assert.equal(e.web_sq_live_state(8),31);
turn(3,1);assert.equal(e.web_sq_test_get(0,0,31,0),128);shot('19-seq-step32');
turn(0,-16);assert.equal(e.web_sq_live_state(8),15);
press(4);turn(3,-32);assert.equal(e.web_sq_test_length(0),1);
assert.equal(e.web_sq_test_get(0,0,31,0),128,'hidden hit survives shortening');
press(9);turn(0,32);assert.equal(e.web_sq_live_state(8),15);press(4);turn(3,32);assert.equal(e.web_sq_test_length(0),32);
assert.equal(e.web_sq_test_get(0,0,31,0),128);
assert.ok(e.web_sq_test_encoded(0)>0);
turn(4,1);press(13);assert.equal(e.web_sq_live_state(13),0,'copy does not select until confirmed');press(13);settle();let duplicate=e.web_sq_live_state(13);
assert.notEqual(duplicate,0);assert.equal(e.web_sq_test_length(duplicate),32);
assert.equal(e.web_sq_test_get(duplicate,0,16,0),128);assert.equal(e.web_sq_test_get(duplicate,0,31,0),128);
press(9);turn(2,-20);
for(let pad=0;pad<16;pad++)for(let step=0;step<32;step++)e.web_sq_test_hit(0,pad,step,0,0,0,0);
for(const step of [0,15,16,31])e.web_sq_test_hit(0,0,step,100,0,0,1);
assert.equal(e.web_sq_test_encoded(0),8+7+4*4);assert.equal(e.web_sq_test_encoding(),0);
e.web_sq_test_start(0);
function reachStep(step){for(let j=0;j<3000;j++){e.web_render(256);if(e.web_sq_test_state(1)===step)return;}throw Error('did not reach step '+step);}
reachStep(15);assert.equal(e.web_sq_test_state(2),2);reachStep(16);assert.equal(e.web_sq_test_state(2),3);
reachStep(31);assert.equal(e.web_sq_test_state(2),4);reachStep(0);assert.equal(e.web_sq_test_state(2),5);
e.web_sq_test_stop();
e.web_sq_test_rec(1);e.web_sq_test_start(0);reachStep(16);e.web_ud_device_midi(1,0x90,36,73);e.web_render(256);
assert.equal(e.web_sq_test_get(0,0,16,0),73);assert.equal(e.web_sq_test_get(0,0,16,3),2);e.web_sq_test_stop();e.web_sq_test_rec(0);
console.log('PASS: 32-step SELECT navigation, retained hidden hits, codec-backed duplicate, step 16/17/32 playback and second-half MIDI recording');
