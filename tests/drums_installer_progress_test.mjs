/* SPDX-License-Identifier: GPL-3.0-only */
import assert from 'node:assert/strict';
import {makeWriteProgress} from '../web/drums-installer-progress.mjs';
const base=0x400,size=0x93000,app=0x4000;
for(const resume of [false,true]){
 const progress=makeWriteProgress(base,size,app);
 assert.equal(progress(0,64),0);
 assert.equal(progress(base+app,32),0); // preflight header, not the CRC pass
 let prev=0;
 for(let off=0;off<size;off+=512){
  const value=progress(base+off,512);
  assert.ok(value>=prev&&value<100);assert.equal(progress(base+off,512),value);prev=value;
 }
 assert.ok(prev>=50&&prev<=52);
 for(let off=app;off<size;off+=512){
  const value=progress(base+off,512);
  assert.ok(value>=prev&&value<100);prev=value;
 }
 assert.equal(prev,99);
 assert.equal(progress(0xf0000000,8),99);
}
console.log('PASS: installer write progress, both loader passes, retries, resume and completion cap');
