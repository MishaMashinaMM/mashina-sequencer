/* SPDX-License-Identifier: GPL-3.0-only */
// The bundled loader reads flash.bin once for CRC, then reads the app
// area sector by sector for programming. Its progress counter counts
// requests, including retries, not bytes. Track the two sequential passes
// using logical package addresses (excluding the FWSC identity markers).
// This is transfer progress, not proof of a successful flash: the UI
// reserves 100% for the verified device identity after reboot.
export function makeWriteProgress(flashOffset,flashSize,appBase){
 const appStart=flashOffset+appBase,end=flashOffset+flashSize;
 const total=flashSize+flashSize-appBase;
 let checked=flashOffset,written=appStart,percent=0;
 return (addr,len)=>{
  if(!Number.isSafeInteger(addr)||!Number.isSafeInteger(len)||len<=0||addr<flashOffset||addr+len>end)return percent;
  if(checked<end){
   // Ignore the preliminary app header read; only contiguous CRC reads
   // extend this frontier. A retry cannot inflate progress.
   if(addr<=checked&&addr+len>checked)checked=addr+len;
  }else if(addr>=appStart&&addr<=written&&addr+len>written){
   written=addr+len;
  }
  percent=Math.min(99,Math.floor(100*((checked-flashOffset)+(written-appStart))/total));
  return percent;
 };
}
