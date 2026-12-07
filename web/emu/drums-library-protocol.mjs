/* SPDX-License-Identifier: GPL-3.0-only
 * Shared browser/Node protocol codec. Transport supplies async exchange(args)
 * with the command-110 payload, returns reply payload without SysEx wrapper.
 */
export const CMD=110;
export const KIND={CURRENT:0,KIT:1,PROJECT:2};
export const RC={OK:0,INVALID:1,IO:2,EMPTY:3,REFERENCED:4,FOREIGN:5,LOCKED:6,STALE:7,SESSION:8,CRC:9};
export const p14=n=>[n&127,(n>>>7)&127];
export const u14=(a,o=0)=>a[o]|a[o+1]<<7;
export const p32=n=>Array.from({length:5},(_,i)=>(n>>>(7*i))&127);
export const u32=(a,o=0)=>(a[o]|a[o+1]<<7|a[o+2]<<14|a[o+3]<<21|a[o+4]<<28)>>>0;
export function crc32(a){let c=0xffffffff;for(const b of a){c^=b;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
export function pack7(a){const out=[];for(let i=0;i<a.length;i+=7){const chunk=a.subarray(i,i+7);let mask=0;for(let j=0;j<chunk.length;j++)mask|=(chunk[j]>>>7)<<j;out.push(mask,...Array.from(chunk,v=>v&127));}return out;}
export function unpack7(a,n){if(a.length!==n+Math.ceil(n/7)||Array.from(a).some(v=>v>127))throw Error('Malformed packed data');const out=new Uint8Array(n);let k=0;for(let i=0;i<n;){const mask=a[k++],m=Math.min(7,n-i);if(mask>>>m)throw Error('Invalid MSB mask');for(let j=0;j<m;j++)out[i++]=a[k++]|((mask>>>j&1)<<7);}return out;}
export class DrumLibraryProtocol {
 constructor(exchange){this.exchange=exchange;this.cap=null;this.busy=false;}
 async req(a){const r=Uint8Array.from(await this.exchange(Uint8Array.from(a)));if(r.length<2||r[0]!==a[0]||r.some(x=>x>127))throw Error('Malformed device reply');if(r[1]){const e=Error(({4:'Object is referenced; remove its assignments first',6:'Stop playback, exit LIVE and release keys',7:'Device changed; refresh before writing',10:'Sequencer storage full',11:'Save all edited patterns, song and LIVE assignments on FM1 first'})[r[1]]||('Device rejected operation ('+r[1]+')'));e.code=r[1];throw e;}return r;}
 async connect(){const r=await this.req([0]);if(r.length!==17||r[2]!==68||r[3]!==82||r[4]!==6||r[5]!==8||r[6]!==0||r[7]!==0||r[8]!==0||r[9]!==112||u14(r,11)!==1184||u14(r,13)!==5020||u14(r,15)!==0)throw Error('Incompatible MASHINA SEQUENCER protocol');this.cap={user:r[5],library:r[6],projects:r[7],sections:r[8],chunk:r[9],ready:!!r[10],sizes:[u14(r,13),u14(r,11),u14(r,15)]};return this.cap;}
 async sampleCapability(){if(this.busy)throw Error('Another transfer is active');const r=await this.req([7]);if(r.length!==10||r[2]!==3||r[3]!==16||r[4]>1||r[9]>15||!u32(r,5))throw Error('Invalid sample capability');return this.sampleCap={slots:r[3],writable:!!r[4],capacity:u32(r,5)};}
 async readSampleBank(progress=()=>{}){
  if(this.busy)throw Error('Another transfer is active');this.busy=true;
  try{return await this._readSampleBank(progress);}finally{this.busy=false;}
 }
 async _readSampleBank(progress){
  const r=await this.req([8]);if(r.length!==15||r[8]>15||r[13]>15||r[14]>1)throw Error('Malformed sample bank reply');
  const token=u14(r,2),len=u32(r,4),fingerprint=u32(r,9),restart=!!r[14];
  try{
   if(!this.sampleCap||len<512||len>512+this.sampleCap.capacity)throw Error('Invalid sample bank size');
   const data=new Uint8Array(len);
   for(let off=0;off<len;){
    const n=Math.min(112,len-off),part=await this.req([9,...p14(token),...p32(off),n]);
    if(part.length<10||u14(part,2)!==token||u32(part,4)!==off||part[8]>15||part[9]!==n)throw Error('Sample read reply mismatch');
    data.set(unpack7(part.subarray(10),n),off);off+=n;progress('Reading samples',off,len);
   }
   const d=new DataView(data.buffer);
   if(String.fromCharCode(...data.subarray(0,4))!=='SMP3'||d.getUint32(4,true)!==3||d.getUint32(12,true)!==len-512||
      d.getUint32(508,true)!==fingerprint||crc32(data.subarray(0,508))!==fingerprint||
      crc32(data.subarray(512))!==d.getUint32(16,true))throw Error('Sample read checksum mismatch');
   return {data,fingerprint,restart};
  }finally{try{await this.req([6,...p14(token)]);}catch{}}
 }
 async writeSampleBank(input,expected,progress=()=>{}){
  if(this.busy)throw Error('Another transfer is active');this.busy=true;let token=0;
  try{
   if(!this.cap?.ready||!(input instanceof Uint8Array)||input.length<512||!this.sampleCap?.writable||input.length>512+this.sampleCap.capacity||
      !Number.isInteger(expected)||expected<0||expected>0xffffffff)throw Error('Invalid sample write');
   const data=input.slice(),d=new DataView(data.buffer);
   if(String.fromCharCode(...data.subarray(0,4))!=='SMP3'||d.getUint32(4,true)!==3||d.getUint32(8,true)!==0||
      d.getUint32(12,true)!==data.length-512||crc32(data.subarray(512))!==d.getUint32(16,true)||
      crc32(data.subarray(0,508))!==d.getUint32(508,true))throw Error('Invalid sample bank checksum');
   const r=await this.req([10,...p32(expected),0x59]);if(r.length!==4)throw Error('Invalid sample prepare reply');token=u14(r,2);
   progress('Stopping playback',0,data.length);
   let ready=false;
   for(let i=0;i<100;i++){const q=await this.req([13,...p14(token)]);if(q.length!==3||q[2]>1)throw Error('Invalid PANIC acknowledgement');if(q[2]){ready=true;break;}await new Promise(resolve=>setTimeout(resolve,30));}
   if(!ready)throw Error('FM1 did not become quiet. Stop sequencers and release all keys; no sample bytes written.');
   for(let off=0;off<data.length;){
    const end=Math.min(off+112,off<512?512:data.length),chunk=data.subarray(off,end);
    const part=await this.req([11,...p14(token),...p32(off),chunk.length,...pack7(chunk)]);
    if(part.length!==9||u14(part,2)!==token||part[8]>15||u32(part,4)!==end)throw Error('Sample write reply mismatch');
    off=end;progress('Writing samples',off,data.length);
   }
   progress('Committing and verifying samples',data.length,data.length);
   const committed=await this.req([12,...p14(token),0x59]);token=0;
   if(committed.length!==7||committed[6]>15)throw Error('Invalid sample commit reply');
   const verify=await this._readSampleBank(progress);
   if(verify.restart||verify.fingerprint!==u32(committed,2)||verify.data.length!==data.length)throw Error('STOP: sample commit readback mismatch');
   // Sequence and header CRC are generated by FM1, not the browser.
   const normalized=verify.data.slice(),v=new DataView(normalized.buffer);
   v.setUint32(8,0,true);v.setUint32(508,crc32(normalized.subarray(0,508)),true);
   if(normalized.some((x,i)=>x!==data[i]))throw Error('STOP: sample byte-for-byte readback mismatch');
   return verify;
  }finally{if(token)try{await this.req([6,...p14(token)]);}catch{}this.busy=false;}
 }
 async read(kind,id){if(this.busy)throw Error('Another transfer is active');this.busy=true;try{return await this._read(kind,id);}finally{this.busy=false;}}
 async _read(kind,id){if(!this.cap)throw Error('Connect first');const r=await this.req([1,kind,id]);if(r.length!==11||u14(r,4)!==this.cap.sizes[kind]||r[10]>15)throw Error('Invalid record size or CRC');const token=u14(r,2),size=u14(r,4),crc=u32(r,6),data=new Uint8Array(size);try{for(let off=0;off<size;){const n=Math.min(this.cap.chunk,size-off),part=await this.req([2,...p14(token),...p14(off),n]);if(part.length<7||u14(part,2)!==token||u14(part,4)!==off||part[6]!==n)throw Error('Read reply mismatch');data.set(unpack7(part.subarray(7),n),off);off+=n;}if(crc32(data)!==crc)throw Error('Read checksum mismatch');return {kind,id,crc,data};}finally{try{await this.req([6,...p14(token)]);}catch{}}}
 async write(kind,id,data,expected,{allowReferenced=false}={}){if(this.busy)throw Error('Another transfer is active');this.busy=true;let token=0;try{if(!this.cap||!this.cap.ready||!(data instanceof Uint8Array)||data.length!==this.cap.sizes[kind]||!Number.isInteger(expected)||expected<0||expected>0xffffffff)throw Error('Invalid prepared write');data=data.slice();const desired=crc32(data);const r=await this.req([3,kind,id,allowReferenced?1:0,...p32(expected),...p32(desired)]);if(r.length!==6||u14(r,4)!==data.length)throw Error('Prepare reply mismatch');token=u14(r,2);for(let off=0;off<data.length;){const chunk=data.subarray(off,off+this.cap.chunk),part=await this.req([4,...p14(token),...p14(off),chunk.length,...pack7(chunk)]);off+=chunk.length;if(part.length!==6||u14(part,2)!==token||u14(part,4)!==off)throw Error('Write chunk mismatch');}const committed=await this.req([5,...p14(token),0x59]);token=0;if(committed.length!==7||committed[6]>15||u32(committed,2)!==desired)throw Error('Commit checksum mismatch');const readback=await this._read(kind,id);if(readback.crc!==desired||readback.data.some((x,i)=>x!==data[i]))throw Error('STOP: readback mismatch');return readback;}finally{if(token)try{await this.req([6,...p14(token)]);}catch{}this.busy=false;}}
}
