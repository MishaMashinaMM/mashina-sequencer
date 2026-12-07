#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble an isolated SEQUENCER hardware-test installer. Never publish Pages."""
import hashlib, json, os, shutil, subprocess, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root/"build/sequencer-device-installer"
fw=out/"firmware"
fw.mkdir(parents=True,exist_ok=True)
name="mashina-sequencer-0.1-device-test.fwsc"
raw=(root/"build"/name).read_bytes()
sys.path.insert(0,str(root/"web"))
import make_site
assert make_site.product_of(raw)=="FM-1_919"
assert b"FELUCCA-LOADER-1" in raw
digest=hashlib.sha256(raw).hexdigest()
(fw/name).write_bytes(raw)
(fw/"manifest.json").write_text(json.dumps({"product":"FM-1_919","file":name,"sha256":digest,"commit":os.environ.get("GITHUB_SHA","local")},indent=2))
(fw/"SHA256SUMS").write_text(digest+"  "+name+"\n")
for f in ("LICENSE","LICENSING.md"): shutil.copy(root/f,fw/f)
shutil.copytree(root/"LICENSES",fw/"LICENSES",dirs_exist_ok=True)
shutil.copy(root/"build/sequencer-device-build.log",fw/"BUILD-LOG.txt")
for src,dst in (("sequencer-installer.html","index.html"),("drums-installer.css","drums-installer.css"),("sequencer-installer.mjs","sequencer-installer.mjs"),("drums-installer-progress.mjs","drums-installer-progress.mjs"),("fm1pkg.js","fm1pkg.mjs"),("fm1ota.js","fm1ota.mjs"),("mashina-nav.js","mashina-nav.js"),("mashina-nav.css","mashina-nav.css"),("mashina-manual-locale.js","mashina-manual-locale.js")):
    shutil.copy(root/"web"/src,out/dst)
# The source modules are standalone; preserve any internal imports with .mjs.
for p in (out/"fm1pkg.mjs",out/"fm1ota.mjs"):
    p.write_text(p.read_text().replace("./fm1pkg.js","./fm1pkg.mjs").replace("./fm1ota.js","./fm1ota.mjs"))
(out/"web-library").mkdir(exist_ok=True)
library=root/"build/starter-web-library"
for p in library.iterdir():
    if p.is_file() and p.name!="guide.html":
        shutil.copy(p,out/"web-library"/p.name)
assert (out/"web-library/index.html").is_file()
assert (out/"web-library/felucca.wasm").is_file()
assert (out/"web-library/sequencer-library-ui.mjs").is_file()
(out/"manual").mkdir(exist_ok=True)
# Render all six user manuals and their Web Library chapters from Markdown.
(out/"web-library/guide.html").write_text("", encoding="utf-8")
make_site.manual(out)
# Node parses the same package and confirms structural checks used by browser.
subprocess.run(["node","--input-type=module","-e", """
import fs from 'node:fs';import assert from 'node:assert/strict';
import {Package,productOf,logicalImage} from './fm1pkg.mjs';
const raw=new Uint8Array(fs.readFileSync('firmware/mashina-sequencer-0.1-device-test.fwsc'));
const p=new Package(raw);assert.equal(productOf(raw),'FM-1_919');assert.equal(p.product,'FM-1_919');
assert.equal(p.flashSize,0x93000);assert.equal(p.app.size,0x54A90);assert.equal(p.appBase,0x4000);assert.equal(p.appOff,0x4120);
assert.ok(p.entries.some(e=>e.name==='ota.bin'));assert.equal(logicalImage(raw).length,raw.length-20);
console.log('PASS: SEQUENCER FWSC identity, layout and OTA entry');
"""],cwd=out,check=True)
(out/"READ-ME-FIRST.txt").write_text("""MASHINA SEQUENCER v0.1 — EXPERIMENTAL USB SAMPLE BANK hardware test, not a public release.
USB serial diagnostic console disabled; USB MIDI/audio retained.
The USB host mode has NOT been verified on hardware. See USB-SAMPLE-BANK-EXPERIMENT.md.
Never connect a computer in USB host mode. Use a compatible externally powered OTG adapter.
IMPORTANT: Every installation resets saved patterns, songs, LIVE assignments
and all sample audio to the starter collection. Stop playback, save edits,
and use the included Web Library BACKUP > Read and save complete backup
before EVERY installation; restore it afterward. User samples are NOT kept.
Older preview builds cannot export sequence objects; use disposable test
sequences on those builds and back up kits/samples with their matching tools.
Fresh incompatible layout initializes USER 001 STARTER KIT (other slots empty).
Connect exactly one known-supported FM1. Keep working recovery firmware handy.
Extract the whole archive; run py -m http.server 8000 in the extracted folder.
Open http://localhost:8000 in Chrome or Edge, acknowledge the warning, install.
Do not disconnect USB or power during installation.
Verify identity FM-1_919, boot, starter audio, MIDI and both Bluetooth devices.
Read the full manual in manual/index.html (six languages). Test USB MIDI\nclock and sequenced note output, external clock over USB/TRS/BT, and note-off\nbehavior before relying on synchronization on stage.\nTest save and power-cycle restore of patterns (including step 32), songs and LIVE;
test switching, count-in, repeat, random, MIDI recording and dense playback.
Do not reflash to test persistence: power-cycle instead. Actual device
performance and power-loss recovery have not yet been physically verified.
""",encoding="utf-8")
print("PASS: standalone sequencer installer, manifest and checksums")

shutil.copy(root/'docs/USB-SAMPLE-BANK-EXPERIMENT.md',out/'USB-SAMPLE-BANK-EXPERIMENT.md')
