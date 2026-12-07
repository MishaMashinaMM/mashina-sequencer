/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {readFileSync,mkdirSync,writeFileSync} from 'node:fs';
const wasm=readFileSync('build/emu/felucca.wasm');
async function boot(snapshot){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();
 if(snapshot)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(snapshot);
 e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();return e;
}
let e=await boot();
function snapshot(){return Uint8Array.from(new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()));}
function settle(){for(let j=0;j<12;j++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
const s=f=>e.web_sq_browser_state(f),row=k=>e.web_sq_browser_row(k);
assert.equal(e.web_sq_seed_browser(),0);e=await boot(snapshot());
press(4);turn(0,1);assert.equal(s(0),1);assert.equal(s(4),505);assert.equal(row(0),1);assert.equal(row(15),16);
turn(3,1);assert.equal(s(5),16);assert.equal(row(0),17);
turn(4,1);assert.equal(s(5),504);assert.equal(s(7),496);assert.equal(s(8),9);assert.equal(row(8),505);
turn(3,-1);assert.equal(s(5),488);assert.equal(s(7),480);assert.equal(row(8),489);
turn(4,-1);assert.equal(s(5),0);
turn(1,1);assert.equal(s(1),1);assert.equal(row(0),44);assert.equal(row(1),43);assert.equal(row(2),42);assert.equal(row(3),45);assert.equal(row(4),41);
turn(1,1);assert.equal(s(1),2);assert.equal(s(4),3);assert.equal(row(0),42);assert.equal(row(1),45);assert.equal(row(2),41);
turn(1,1);assert.equal(s(1),4);assert.equal(s(4),40);assert.equal(row(0),40);assert.equal(row(15),25);
turn(5,16);assert.equal(s(2),16);assert.equal(s(4),40);
turn(6,3);assert.equal(s(3),3);assert.equal(s(4),40,'hidden pad beyond length does not count');
turn(6,1);assert.equal(s(4),0);turn(6,-1);assert.equal(s(4),40);
turn(3,1);assert.equal(s(5),16);assert.equal(row(0),24);
turn(4,1);assert.equal(s(7),32);assert.equal(s(8),8);assert.equal(row(7),1);
turn(4,-1);assert.equal(s(6),39);
press(12);assert.equal(s(9),1);press(12);assert.equal(s(9),0);assert.equal(e.web_sq_store_count(1),505);
press(12);press(13);assert.notEqual(e.web_sq_store_result(),0,'protected by bank 16');assert.equal(e.web_sq_store_count(1),505);
turn(2,1);assert.equal(s(6),38);
press(10);assert.equal(e.web_sq_test_state(0),1);assert.equal(e.web_sq_test_state(3),38);press(12);assert.equal(s(9),0);press(10);assert.equal(e.web_sq_test_state(0),0);
press(12);press(13);settle();assert.equal(e.web_sq_store_result(),0);assert.equal(e.web_sq_store_count(1),504);assert.equal(s(4),39);assert.equal(s(6),37);assert.equal(s(2),16);assert.equal(s(3),3);
mkdirSync('build/emu/screens',{recursive:true});
const pix=new Uint16Array(e.memory.buffer,e.web_screen(),240*240),rgb=new Uint8Array(240*240*3);
for(let i=0;i<pix.length;i++){let v=pix[i];rgb[i*3]=Math.round(((v>>11)&31)*255/31);rgb[i*3+1]=Math.round(((v>>5)&63)*255/63);rgb[i*3+2]=Math.round((v&31)*255/31);}
writeFileSync('build/emu/screens/19-pattern-browser.ppm',Buffer.concat([Buffer.from('P6\n240 240\n255\n'),Buffer.from(rgb)]));
press(13);assert.equal(e.web_ud_ui_state(0),12);assert.equal(e.web_sq_live_state(13),37);
press(4);assert.equal(s(0),1,'EDIT returns directly to browser after selecting a pattern');assert.equal(s(1),4);assert.equal(s(2),16);assert.equal(s(3),3);
turn(1,-3);turn(5,-16);turn(6,-3);assert.equal(s(1),0);assert.equal(s(4),504);
turn(6,1);assert.equal(s(3),1);assert.equal(s(4),232);
turn(6,1);assert.equal(s(3),2);assert.equal(s(4),233);
turn(0,-1);assert.equal(s(0),0);
console.log('PASS: 505-pattern browser, 16 rows, ID/alphabetical/tie-break/letter filters, exact length and active pads, page/endpoint jumps, audition, protected delete, filter retention, select');
