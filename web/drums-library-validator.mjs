/* SPDX-License-Identifier: GPL-3.0-only
 * Native firmware validators run in a private, offline WASM instance.
 * No data is sent to a server or to the connected FM1.
 */
import {KIND,SIZE,USER_COUNT,LIBRARY_COUNT,kitItem} from './drums-library-core.mjs';
export async function createValidator(bytes){
 const {instance}=await WebAssembly.instantiate(bytes,{}),e=instance.exports;
 e._initialize();e.web_nor_erase();e.web_boot();
 if(!e.web_ud_classic_enabled()||!e.web_ud_validate_record)throw Error('Wrong DRUMS validator build');
 function validate(k,d){
  if(!(d instanceof Uint8Array)||d.length!==SIZE[k])return false;
  new Uint8Array(e.memory.buffer,e.web_ud_validate_buffer(),d.length).set(d);
  return e.web_ud_validate_record(k,d.length)===1;
 }
 const factory=Array.from({length:LIBRARY_COUNT},(_,i)=>{
  if(e.web_ud_library_read(USER_COUNT+i)!==0)throw Error('Factory kit '+(i+1)+' unavailable');
  const d=new Uint8Array(e.memory.buffer,e.web_ud_library_entry(),SIZE[KIND.KIT]).slice();
  if(!validate(KIND.KIT,d))throw Error('Invalid factory record');return kitItem(d,'Factory',i+USER_COUNT);
 });
 return {validate,factory};
}
