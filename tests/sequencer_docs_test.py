"""Verify the six current manuals, Web Library chapters and local anchors."""
from pathlib import Path
from html.parser import HTMLParser
import re

root = Path(__file__).resolve().parents[1]
langs = ('en', 'es', 'ja', 'ru', 'sr', 'hi')
required = ('CLOCK IN', 'CLOCK OUT', 'TRANSPORT RX', 'TRANSPORT TX',
            'MIDI OUT', 'LOCAL AUDIO', 'NOTE GATE', 'BT1', 'BT2',
            'JP-1', 'SMC-PAD', 'F8', 'CH16', 'CONTINUE', 'Read FM1',
            'Save collection', 'Write to FM1', 'USB MIDI', 'STARTER KIT', 'USB STORAGE', 'MASHINA-SEQUENCER', '11/11', 'Export USB sample bank', '.SMP', '96 KiB', '80 KiB', 'STORAGE FULL')
for lang in langs:
    name = 'MASHINA_MANUAL.md' if lang == 'en' else f'MASHINA_MANUAL.{lang}.md'
    text = (root/'docs'/name).read_text(encoding='utf-8')
    assert text.startswith('# MASHINA SEQUENCER'), name
    for label in required:
        assert label in text, (name, label)
    assert len(re.findall(r'^### .* [A-E] — ', text, re.M)) == 5, name
    assert len(re.findall(r'^## [1-8]\. ', text, re.M)) == 8, name

class Scan(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = set()
        self.anchors = []
        self.langs = []
    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if 'id' in a:
            assert a['id'] not in self.ids, a['id']
            self.ids.add(a['id'])
        if a.get('href', '').startswith('#'):
            self.anchors.append(a['href'][1:])
        if tag == 'article':
            self.langs.append(a.get('data-manual-lang'))

for filename in ('manual/index.html', 'web-library/guide.html'):
    s = Scan()
    html = (root/'build/docs-preview'/filename).read_text(encoding='utf-8')
    assert '<title>MASHINA SEQUENCER' in html
    s.feed(html)
    assert s.langs == list(langs), filename
    assert all(a in s.ids for a in s.anchors), filename
    assert '<!--MASHINA_MANUAL_CONTENT-->' not in html
    assert '<!--LOCALIZED_LIBRARY_GUIDE-->' not in html
print('PASS: six manuals, five MIDI examples per language, six localized library guides, valid local anchors')
