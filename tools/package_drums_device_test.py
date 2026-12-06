#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble an isolated DRUMS hardware-test installer. Never publish Pages."""
import hashlib, json, os, shutil, subprocess, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root/"build/drums-device-installer"
fw=out/"firmware"
fw.mkdir(parents=True,exist_ok=True)
name="mashina-drums-1.1-device-test.fwsc"
raw=(root/"build"/name).read_bytes()
sys.path.insert(0,str(root/"web"))
import make_site
assert make_site.product_of(raw)=="FM-1_918"
assert b"FELUCCA-LOADER-1" in raw
digest=hashlib.sha256(raw).hexdigest()
(fw/name).write_bytes(raw)
(fw/"manifest.json").write_text(json.dumps({"product":"FM-1_918","file":name,"sha256":digest,"commit":os.environ.get("GITHUB_SHA","local")},indent=2))
(fw/"SHA256SUMS").write_text(digest+"  "+name+"\n")
for f in ("LICENSE","LICENSING.md"): shutil.copy(root/f,fw/f)
shutil.copytree(root/"LICENSES",fw/"LICENSES",dirs_exist_ok=True)
shutil.copy(root/"build/drums-device-build.log",fw/"BUILD-LOG.txt")
for src,dst in (("drums-installer.html","index.html"),("drums-installer.css","drums-installer.css"),("drums-installer.mjs","drums-installer.mjs"),("drums-installer-progress.mjs","drums-installer-progress.mjs"),("fm1pkg.js","fm1pkg.mjs"),("fm1ota.js","fm1ota.mjs"),("mashina-nav.js","mashina-nav.js"),("mashina-nav.css","mashina-nav.css"),("mashina-manual-locale.js","mashina-manual-locale.js")):
    shutil.copy(root/"web"/src,out/dst)
# The source modules are standalone; preserve any internal imports with .mjs.
for p in (out/"fm1pkg.mjs",out/"fm1ota.mjs"):
    p.write_text(p.read_text().replace("./fm1pkg.js","./fm1pkg.mjs").replace("./fm1ota.js","./fm1ota.mjs"))
(out/"web-library").mkdir(exist_ok=True)
shutil.copy(root/"web/presets-library-guide.html",out/"web-library/guide.html")
make_site.manual(out)
# Node parses the same package and confirms structural checks used by browser.
subprocess.run(["node","--input-type=module","-e", """
import fs from 'node:fs';import assert from 'node:assert/strict';
import {Package,productOf,logicalImage} from './fm1pkg.mjs';
const raw=new Uint8Array(fs.readFileSync('firmware/mashina-drums-1.1-device-test.fwsc'));
const p=new Package(raw);assert.equal(productOf(raw),'FM-1_918');assert.equal(p.product,'FM-1_918');
assert.equal(p.flashSize,0x93000);assert.equal(p.app.size,0x7CA90);assert.equal(p.appBase,0x4000);assert.equal(p.appOff,0x4120);
assert.ok(p.entries.some(e=>e.name==='ota.bin'));assert.equal(logicalImage(raw).length,raw.length-20);
console.log('PASS: DRUMS FWSC identity, layout and OTA entry');
"""],cwd=out,check=True)
(out/"READ-ME-FIRST.txt").write_text("""MASHINA DRUMS v1.1

DRUM-SMP: 16 sample slots sharing 228,864 audio bytes. No embedded samples.
On SEL, select DRUM-SMP using K3 and select a sample using K4.
Use the matching Web Library SAMPLES tab to import audio, choose any of five
rates, and write samples. Stop external sequencers before writing. FM1 enters
PANIC MODE during upload and activates verified samples immediately.
Save your sample collection before writing; interrupted uploads can erase it.
Export SMP2 sample collections with the previous Web Library before flashing;
this new single-bank format cannot read the old on-device sample banks.
Firmware updates may erase sample audio. Before every update, Read FM1 and
Save collection in SAMPLES; restore that collection afterward if necessary.
Back up kits and projects separately. This build uses 16 USER + 16 LIBRARY.
The earlier 32+32 kit layout requires a portable collection backup.

Back up original MASHINA using its own Web Library before flashing.
First DRUMS installation initializes incompatible stored data automatically.
Connect exactly one FM1. Extract the whole archive, then in the extracted
folder run py -m http.server 8000 and open http://localhost:8000 in Chrome
or Edge. Check the acknowledgement, install, and leave power/USB connected.
The device should report FM-1_918 and MASHINA DRUMS. The matching Web Library manager is distributed separately. Use the matching DRUMS Web Library.
Keep the original MASHINA installer and backup available for recovery.
""",encoding="utf-8")
print("PASS: standalone installer, manifest, checksums and six-language manual")
