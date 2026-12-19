// SPDX-License-Identifier: GPL-3.0-only
// DRUM-SMP staging model, not the inherited Jiant sample-bank codec.
// Budget is supplied by the device's negotiated payload capacity.
export const SAMPLE_SLOTS = 32;
export const SAMPLE_RATES = Object.freeze([8000, 11025, 16000, 22050, 32000]);
export const emptySamples = () => Array(SAMPLE_SLOTS).fill(null);
function validSlot(sample) {
  if (sample === null) return;
  if (!sample || typeof sample.name !== 'string' ||
      !/^[ -~]{1,16}$/.test(sample.name) || !sample.name.trim() ||
      !SAMPLE_RATES.includes(sample.rate) ||
      !(sample.pcm instanceof Int8Array) || sample.pcm.byteLength === 0)
    throw new Error('Invalid DRUM-SMP sample');
}
export function sampleBudget(slots, capacity) {
  if (!Array.isArray(slots) || slots.length !== SAMPLE_SLOTS ||
      !Number.isSafeInteger(capacity) || capacity <= 0)
    throw new Error('Invalid sample bank or device capacity');
  let used = 0, count = 0;
  const entries = Array.from(slots, (sample, i) => {
    validSlot(sample);
    const bytes = sample === null ? 0 : sample.pcm.byteLength;
    used += bytes;
    if (bytes) count++;
    return {slot: i + 1, name: sample?.name ?? '', rate: sample?.rate ?? 0,
      bytes, seconds: bytes ? bytes / sample.rate : 0};
  });
  return {capacity, used, count, remaining: Math.max(0, capacity-used),
    over: Math.max(0, used-capacity), fits: used <= capacity, entries};
}
// Replacing/clearing a slot never renumbers other slots (kit references).
export function stageSample(slots, index, sample) {
  if (!Array.isArray(slots) || slots.length !== SAMPLE_SLOTS ||
      !Number.isInteger(index) || index < 0 || index >= SAMPLE_SLOTS)
    throw new Error('Invalid sample slot');
  validSlot(sample);
  const next = slots.slice();
  next[index] = sample === null ? null : {
    name: sample.name, rate: sample.rate, pcm: sample.pcm.slice()
  };
  return next;
}
// Call before starting a write. Over-budget banks are never truncated.
export function prepareSamplePayload(slots, capacity) {
  const budget = sampleBudget(slots, capacity);
  if (!budget.fits) throw new Error('Sample bank exceeds device capacity by '+budget.over+' bytes');
  const pcm = new Uint8Array(budget.used);
  let offset = 0;
  const descriptors = Array.from(slots, sample => {
    if (sample === null) return {offset:0,length:0,rate:0,name:''};
    const length = sample.pcm.byteLength;
    const desc = {offset,length,rate:sample.rate,name:sample.name};
    pcm.set(new Uint8Array(sample.pcm.buffer,sample.pcm.byteOffset,length),offset);
    offset += length;
    return desc;
  });
  return {pcm, descriptors, budget};
}

export const SAMPLE_HEADER_BYTES=1024;
function bankCRC(a){let c=0xffffffff;for(const b of a){c^=b;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
export function encodeSampleBank(slots,capacity){
  const {pcm,descriptors}=prepareSamplePayload(slots,capacity);
  const data=new Uint8Array(SAMPLE_HEADER_BYTES+pcm.length),d=new DataView(data.buffer);
  data.set([83,77,80,52]);d.setUint32(4,4,true);d.setUint32(12,pcm.length,true);
  d.setUint32(16,bankCRC(pcm),true);
  descriptors.forEach((s,i)=>{const off=20+i*28;
    d.setUint32(off,s.offset,true);d.setUint32(off+4,s.length,true);d.setUint32(off+8,s.rate,true);
    data.set(new TextEncoder().encode(s.name),off+12);
  });
  d.setUint32((SAMPLE_HEADER_BYTES-4),bankCRC(data.subarray(0,(SAMPLE_HEADER_BYTES-4))),true);data.set(pcm,SAMPLE_HEADER_BYTES);return data;
}
export function decodeSampleBank(data,capacity){
  if(!(data instanceof Uint8Array)||data.length<SAMPLE_HEADER_BYTES||data.length>SAMPLE_HEADER_BYTES+capacity)throw Error('Invalid sample bank size');
  const d=new DataView(data.buffer,data.byteOffset,data.byteLength),used=d.getUint32(12,true);
  if(String.fromCharCode(...data.subarray(0,4))!=='SMP4'||d.getUint32(4,true)!==4||used!==data.length-SAMPLE_HEADER_BYTES||
     bankCRC(data.subarray(0,(SAMPLE_HEADER_BYTES-4)))!==d.getUint32((SAMPLE_HEADER_BYTES-4),true)||bankCRC(data.subarray(SAMPLE_HEADER_BYTES))!==d.getUint32(16,true)||
     data.subarray(20+SAMPLE_SLOTS*28,(SAMPLE_HEADER_BYTES-4)).some(Boolean))throw Error('Invalid sample bank checksum or padding');
  let slots=emptySamples(),next=0;
  for(let i=0;i<SAMPLE_SLOTS;i++){
    const p=20+i*28,offset=d.getUint32(p,true),length=d.getUint32(p+4,true),rate=d.getUint32(p+8,true);
    if(!length){if(data.subarray(p,p+28).some(Boolean))throw Error('Invalid empty slot');continue;}
    if(offset!==next||length>used-next)throw Error('Invalid sample offset');
    const chars=data.subarray(p+12,p+28),end=chars.indexOf(0);
    if(end>=0&&chars.subarray(end).some(Boolean))throw Error('Invalid sample name padding');
    const name=String.fromCharCode(...(end<0?chars:chars.subarray(0,end)));
    slots=stageSample(slots,i,{name,rate,pcm:new Int8Array(data.slice(SAMPLE_HEADER_BYTES+offset,SAMPLE_HEADER_BYTES+offset+length).buffer)});
    next+=length;
  }
  if(next!==used)throw Error('Invalid sample payload length');
  return slots;
}
