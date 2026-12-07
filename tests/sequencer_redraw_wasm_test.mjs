/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
const clear=()=>e.web_screen_metrics(0),pixels=()=>e.web_screen_metrics(1);
const image=()=>new Uint16Array(e.memory.buffer,e.web_screen(),240*240).slice();
const settle=()=>{for(let i=0;i<8;i++)e.web_render(1024);};
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
function sameAsFull(label){const actual=image();e.web_screen_force();assert.deepEqual(image(),actual,label+' incremental pixels differ from full redraw');}
function change(label,k,d){const n=clear();turn(k,d);assert.equal(clear(),n,label+' must not clear the full LCD');sameAsFull(label);}
press(9);assert.equal(e.web_ud_ui_state(0),12);
change('SEQ step',0,1);change('SEQ pad',1,1);change('SEQ hit',3,1);change('SEQ time',4,1);change('SEQ pitch',5,1);change('SEQ layer',6,1);
press(4);assert.equal(e.web_ud_ui_state(0),4);change('EDIT length',3,1);change('EDIT action',4,1);
turn(0,1);change('EDIT browser filter',1,1);change('EDIT browser length',5,1);change('EDIT browser pad filter',6,1);
press(3);assert.equal(e.web_ud_ui_state(0),8);change('LFO row',1,1);
for(let page=1;page<4;page++){turn(0,1);change('LFO page '+page+' K1',3,1);change('LFO page '+page+' K3',5,1);}
press(1);assert.equal(e.web_ud_ui_state(0),14);change('SEL key',1,1);change('SEL pattern',3,1);
turn(0,1);change('SEL level',4,-1);turn(0,1);change('SEL MIDI key',1,1);change('SEL MIDI note',4,1);
press(9);e.web_sq_test_start(0);settle();
let n=clear(),p=pixels(),steps=0,prior=e.web_sq_test_state(1);
for(let i=0;i<160;i++){e.web_render(512);const s=e.web_sq_test_state(1);if(s!==prior){steps++;prior=s;}}
assert.ok(steps>=8);assert.equal(clear(),n,'running SEQ must never clear full LCD');assert.ok(pixels()-p<steps*12000,'playback must transfer small cursor regions, not the full grid');
e.web_sq_test_stop();settle();sameAsFull('SEQ stopped');
console.log('PASS: incremental SEL/LFO/EDIT/SEQ pixels match full redraw; no full LCD clears on knob changes or running SEQ, bounded cursor transfer');
