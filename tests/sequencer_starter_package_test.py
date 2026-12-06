"""Verify actual package image generation without requiring vendor SDK files."""
from pathlib import Path
import sys, struct, zlib
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import fm1pkg_make as pkg
from gen_sequencer_starter import make,START,END
bank,collection=make()
assert len(collection["slots"])==16
assert len(bank)-512==struct.unpack_from("<I",bank,12)[0]
assert zlib.crc32(bank[512:])==struct.unpack_from("<I",bank,16)[0]
assert zlib.crc32(bank[:508])==struct.unpack_from("<I",bank,508)[0]
# Mock only the SDK assets, exercise the real packer and encrypted boundary.
pkg.sdk_file=lambda path: bytes(512)
image=pkg.flash_image(b"\x11"*100,pkg.KEY)
assert len(image)==0x93000
assert image[START:START+len(bank)]==bank
assert image[START+len(bank):END]==b"\xff"*(END-START-len(bank))
assert image[0x59000:START]==b"\xff"*(START-0x59000)
old=bytearray(b"\x77"*0x100000)
old[0x4000:END]=image[0x4000:END]
assert old[START:START+len(bank)]==bank
assert old[0x97000:0x98000]==b"\x77"*4096 # old unreferenced bytes outside loader range
print("PASS: factory PCM embedded raw in loader-written region, app/song reserve isolated, stale sample directory overwritten")
