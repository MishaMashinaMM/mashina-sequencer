/* SPDX-License-Identifier: GPL-3.0-only
 * Real button/encoder dispatch. Page memory is session-only; do not
 * persist navigation to NOR or modify kit/song/LIVE formats.
 */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const {instance}=await WebAssembly.instantiate(readFileSync('build/emu/felucca.wasm'),{}),e=instance.exports;
e._initialize();e.web_nor_erase();e.web_boot();for(let i=0;i<200;i++)e.web_render(1024);e.web_sq_test_init();
function settle(){for(let i=0;i<8;i++)e.web_render(1024);}
function press(b){e.web_buttons(1<<b);settle();e.web_buttons(0);settle();}
function turn(k,d){e.web_enc(k,d);settle();}
const section=()=>e.web_ud_ui_state(0),glo=()=>e.web_sq_live_state(9),sel=()=>e.web_sq_live_state(4),lfo=()=>e.web_sq_test_state(4),edit=()=>e.web_sq_browser_state(0);
function awayAndBack(button,read,expected,label){
 for(const other of [0,8,9]){ // FX, ARP or SEQ; never the target section
  press(other);press(button);assert.equal(read(),expected,label+' after visiting '+other);
 }
}
press(1);for(let i=0;i<3;i++){if(i)turn(0,1);assert.equal(sel(),i);awayAndBack(1,sel,i,'SEL '+(i+1));}
press(2);const env=[0,1,2,7];for(let i=0;i<4;i++){if(i)turn(0,1);assert.equal(section(),env[i]);awayAndBack(2,section,env[i],'ENV '+(i+1));}
press(3);for(let i=0;i<4;i++){if(i)turn(0,1);assert.equal(lfo(),i);awayAndBack(3,lfo,i,'LFO '+(i+1));}
press(4);assert.equal(edit(),0);awayAndBack(4,edit,0,'EDIT tools');turn(0,1);assert.equal(edit(),1);awayAndBack(4,edit,1,'EDIT browser');
press(5);turn(0,-10);for(let i=0;i<10;i++){if(i)turn(0,1);assert.equal(glo(),i);awayAndBack(5,glo,i,'GLO '+(i+1));if(i===7)assert.equal(e.web_sq_live_state(10),1,'CC macros screen reopened');}
// HOME is an overlay, not another section. HOME twice returns to the
// exact previous page without cycling it.
press(2);assert.equal(section(),7);press(6);assert.equal(e.web_ud_ui_state(1),1);press(6);assert.equal(e.web_ud_ui_state(1),0);assert.equal(section(),7);
press(0);
// Same-section behavior remains distinct from returning from another section.
press(2);assert.equal(section(),7);press(2);assert.equal(section(),0);
press(3);assert.equal(lfo(),3);press(3);assert.equal(lfo(),0);
console.log('PASS: session page memory for every SEL, ENV, LFO, EDIT and GLO subpage, including CC MACROS; same-section cycling preserved');
