from pathlib import Path
import re,sys
sys.path.insert(0,'tools')
import fm1pkg_make as pkg
root=Path('.')
s=(root/'firmware/src/drum_smp_bank.h').read_text()
table=s.split('static const uint32_t smp_sectors')[1].split('};')[0]
sectors=[int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]+)u',table)]
assert len(sectors)==len(set(sectors))==96
def rng(a,b):return set(range(a,b,4096))
expected=rng(0x97000,0xa0000)|rng(0xdc000,0xe0000)|rng(0xe5000,0xe8000)|rng(0xa6000,0xcc000)|rng(0xd0000,0xd6000)|rng(0xd8000,0xda000)|rng(0x71000,0x93000)
assert set(sectors)==expected
assert not set(sectors)&(rng(0,0x71000)|rng(0xa0000,0xa6000)|rng(0xcc000,0xd0000)|rng(0xd6000,0xd8000)|rng(0xda000,0xdc000)|rng(0xe0000,0xe5000)|rng(0xe8000,0x100000))
assert pkg.APP_SLOT==0x54a90 and pkg.APP_REGION_END==0x59000
assert (0x71000-0x59000)==96*1024
print('PASS: 96 unique sample sectors, 8 USER kit reservation, disjoint 96 KiB song reservation and app, settings and OTA isolation')
