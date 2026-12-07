#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Publish only the installer and emulator from this successful main build."""
import hashlib, json, os, shutil
from pathlib import Path
root = Path(__file__).resolve().parents[1]
p = root/'build/pages'
inst = p/'webapp/installer'
inst.mkdir(parents=True, exist_ok=True)
for name in ('index.html','drums-installer.css','sequencer-installer.mjs','drums-installer-progress.mjs','fm1pkg.mjs','fm1ota.mjs'):
    shutil.copy(p/name, inst/name)
h = inst/'index.html'
s = h.read_text(encoding='utf-8')
for name in ('manual/','web-library/','firmware/','USB-SAMPLE-BANK-EXPERIMENT.md'):
    s = s.replace('href="'+name, 'href="../../'+name)
s = s.replace('not yet verified on a physical FM1', 'USB host and Android transfers not yet verified on hardware')
s = s.replace('href="https://github.com/MishaMashinaMM/mashina-sequencer" aria-label="MASHINA SEQUENCER home"', 'href="../../" aria-label="MASHINA SEQUENCER home"')
h.write_text(s, encoding='utf-8')
j = inst/'sequencer-installer.mjs'
s = j.read_text(encoding='utf-8').replace("'./firmware/", "'../../firmware/").replace("'manual/", "'../../manual/").replace("'web-library/", "'../../web-library/")
j.write_text(s, encoding='utf-8')
shutil.copy(root/'web/sequencer-home.html', p/'index.html')
shutil.copy(root/'docs/sequencer-overview.svg', p/'sequencer-overview.svg')
# Preserve the standalone manual's links, but direct the public installer link to the installer.
m = p/'manual/index.html'
m.write_text(m.read_text(encoding='utf-8').replace('href="../" data-nav-label="installer"', 'href="../webapp/installer/" data-nav-label="installer"'), encoding='utf-8')
meta = json.loads((p/'firmware/manifest.json').read_text())
assert meta['commit'] == os.environ['GITHUB_SHA'], meta
assert meta['product'] == 'FM-1_919', meta
assert hashlib.sha256((p/'firmware'/meta['file']).read_bytes()).hexdigest() == meta['sha256']
assert (p/'emu/felucca.wasm').read_bytes() == (p/'web-library/felucca.wasm').read_bytes()
for name in ('index.html','webapp/installer/index.html','webapp/installer/sequencer-installer.mjs','webapp/installer/fm1ota.mjs','web-library/index.html','web-library/drums-library-protocol.mjs','web-library/sequencer-library-ui.mjs','web-library/starter-samples.bin','web-library/guide.html','manual/index.html','emu/index.html','emu/felucca.wasm','emu/starter-samples.bin','sequencer-overview.svg'):
    assert (p/name).stat().st_size > 0, name
assert '../../firmware/manifest.json' in j.read_text()
assert 'sample-usb' in (p/'web-library/index.html').read_text()
(p/'firmware/SOURCE_COMMIT').write_text(meta['commit']+'\n')
(p/'.nojekyll').touch()
print('PASS: same-commit installer checksum, identical library/emulator WASM, public pages and USB sample export')
