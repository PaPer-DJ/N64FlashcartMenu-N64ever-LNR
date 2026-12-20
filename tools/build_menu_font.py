"""Reproduce the supplemental TTF used by mkfont (fontTools 4.61.1).

Atkinson Hyperlegible Bold is the primary face. Supply only missing menu
characters from Firple, including arrows, star, keycaps and extended Latin.
Use a separate family name and retain the OFL notices for both originals.
This offline step is unnecessary for normal builds.
"""
from pathlib import Path
from fontTools.ttLib import TTFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen

directory = Path(__file__).resolve().parents[1] / 'assets' / 'fonts'
font = TTFont(directory / 'AtkinsonHyperlegible-Bold.ttf', recalcTimestamp=False)
source = TTFont(directory / 'Firple-Bold.ttf')
source_set = source.getGlyphSet()
charset = set((directory / 'menu-latin.txt').read_text(encoding='utf-8').rstrip('\r\n'))
missing = {ord(c) for c in charset} - font.getBestCmap().keys()
scale = font['head'].unitsPerEm / source['head'].unitsPerEm
for cp in sorted(missing):
    key = source.getBestCmap()[cp]
    name = f'lnr{cp:04X}'
    p = DecomposingRecordingPen(source_set)
    source_set[key].draw(p)
    out = TTGlyphPen(None)
    p.replay(TransformPen(out, (scale, 0, 0, scale, 0, 0)))
    font['glyf'][name] = out.glyph()
    font['hmtx'][name] = tuple(round(n * scale) for n in source['hmtx'][key])
    for table in font['cmap'].tables:
        if table.isUnicode():
            table.cmap[cp] = name
if 'DSIG' in font:
    del font['DSIG']
names = font['name']
copyrights = '\n'.join([names.getDebugName(0), source['name'].getDebugName(0),
                        'Supplemental glyphs from Firple by negset. SIL OFL 1.1.'])
for idx, value in {0: copyrights, 1: 'LNR Access', 2: 'Bold',
                   3: '1.000;LNR;LNRAccess-Bold', 4: 'LNR Access Bold',
                   5: 'Version 1.000', 6: 'LNRAccess-Bold',
                   16: 'LNR Access', 17: 'Bold'}.items():
    names.removeNames(nameID=idx)
    names.setName(value, idx, 3, 1, 0x409)
# Match Classic line advance at 17 pt, keep the original ink, hints and outlines.
for table, keys in [("OS/2", ("sTypoAscender", "sTypoDescender", "sTypoLineGap")),
                    ("hhea", ("ascent", "descent", "lineGap"))]:
    for key, value in zip(keys, (820, -265, 0)):
        setattr(font[table], key, value)
font.save(directory / 'LNRAccess-Bold.ttf')
print(f'Added {len(missing)} glyphs to the offline Atkinson variant.')
