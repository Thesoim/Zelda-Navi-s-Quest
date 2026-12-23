#!/usr/bin/env python3
"""Generates the Arabic glyph strip appended to data/images/texts/font.png (original glyphs untouched)
and app/src/main/cpp/game/engine/texts/ArabicGlyphs.h (letter -> glyph cell codes).
Glyph shapes come from Noto Kufi Arabic (tools/NotoKufiArabic.ttf, SIL OFL), rasterised to the game's pixel
style: 1-2px white strokes with the same dark outline and the same 6 colour styles as the Latin font.
A letter takes 1..3 cells (6px advance each, like the Latin letters)."""
import os, sys, unicodedata
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import binary_dilation, label
sys.path.insert(0, os.path.dirname(__file__))
import arabic_font_spec as S

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'tools', 'font_original.png')
TTF = os.path.join(ROOT, 'tools', 'NotoKufiArabic.ttf')
DST = os.path.join(ROOT, 'app/src/main/assets/data/images/texts/font.png')
HDR = os.path.join(ROOT, 'app/src/main/cpp/game/engine/texts/ArabicGlyphs.h')
CELL_W, CELL_H, ORIG_COLS, STYLES = 8, 16, 93, 6
SIZE, WGHT, THR, BASE, SS, MAXCELLS, CX = 11, 500, 0.40, 12, 16, 3, 0.78   # CX: horizontal condensing
CODES = list(range(0x80, 0x100)) + [1,2,3,4,5,6,7,8,11,12] + list(range(14, 32))   # one byte per cell column

im = Image.open(SRC)
pal = im.getpalette()
def idx_of(rgb):
    for i in range(len(pal) // 3):
        if tuple(pal[3*i:3*i+3]) == tuple(rgb):
            return i
    raise SystemExit('colour not in palette: %r' % (rgb,))
rgbim = im.convert('RGB')
KEY = (0, 0, 255)
styles = []
for r in range(STYLES):
    fill = rgbim.getpixel((3, 2 + 16*r)); outl = rgbim.getpixel((1, 3 + 16*r))
    styles.append((idx_of(outl), idx_of(fill)))
key_idx = idx_of(KEY)

font = ImageFont.truetype(TTF, SIZE * SS)
font.set_variation_by_axes([WGHT])

PF = {}
for c in range(0xFE70, 0xFEFD):
    d = unicodedata.decomposition(chr(c))
    if d.startswith('<'):
        tag, rest = d.split(' ', 1)
        PF[(int(rest.split()[0], 16), tag.strip('<>'))] = c
FORMNAME = {'i': 'isolated', 'f': 'final', 'n': 'initial', 'm': 'medial'}

DOTS = {0x628: 1, 0x629: 2, 0x62A: 2, 0x62B: 3, 0x62C: 1, 0x62E: 1, 0x630: 1, 0x632: 1, 0x634: 3, 0x636: 1,
        0x638: 1, 0x63A: 1, 0x641: 1, 0x642: 2, 0x646: 1, 0x64A: 2}

def clean_dots(mask, cp):
    """re-draw the dots as separate single pixels (1 / 2 / 3 dots) so they stay readable at this size"""
    n = DOTS.get(cp, 0)
    if not n:
        return mask
    lab, cnt = label(mask, structure=np.ones((3, 3)))
    if cnt < 2:
        return mask
    sizes = [(lab == i).sum() for i in range(1, cnt + 1)]
    body = 1 + int(np.argmax(sizes))
    small = [i for i in range(1, cnt + 1) if i != body and sizes[i - 1] <= 12]
    if not small:
        return mask
    ys, xs = np.nonzero(np.isin(lab, small))
    cy, cx = int(round(ys.mean())), int(round(xs.mean()))
    out = mask.copy()
    out[np.isin(lab, small)] = False
    pts = {1: [(0, 0)], 2: [(-1, 0), (1, 0)], 3: [(0, -1), (-1, 1), (1, 1)]}[n]
    for dx, dy in pts:
        x, y = cx + dx, cy + dy
        if 0 <= y < out.shape[0] and 0 <= x < out.shape[1]:
            out[y, x] = True
    return out

def render(cp, form):
    """-> list of cells (left to right), each an 8x16 int array (0 bg, 1 white, 2 outline)"""
    ch = chr(PF[(cp, FORMNAME[form])])
    adv = font.getlength(ch) / SS
    n = max(1, min(MAXCELLS, int(round(adv * CX / 6.0))))
    W = 6 * n
    big = Image.new('L', (max(int(adv * SS), 1), CELL_H * SS), 0)
    ImageDraw.Draw(big).text((0, BASE * SS), ch, font=font, fill=255, anchor='ls')
    small = big.resize((W, CELL_H), Image.BOX)
    mask = clean_dots(np.array(small) / 255.0 >= THR, cp)
    full = np.zeros((CELL_H, W + 2), bool)
    full[:, 1:W + 1] = mask
    outline = binary_dilation(full, np.ones((3, 3))) & ~full
    outline[:, 0] = False; outline[:, W + 1] = False        # no outline on the cell seams (joined strokes stay intact)
    cells = []
    for k in range(n):
        cell = np.zeros((CELL_H, CELL_W), int)
        for xx in range(0, 6):
            cell[:, 1 + xx][:] = 0
            cell[:, 1 + xx] = np.where(full[:, 1 + 6*k + xx], 1, np.where(outline[:, 1 + 6*k + xx], 2, 0))
        cells.append(cell)
    # outline columns that fall on the neighbouring cell's edge are dropped on purpose (see above)
    return cells

def flipped_cell(col):
    cell = np.zeros((CELL_H, CELL_W), int)
    for y in range(CELL_H):
        for x in range(7):
            p = rgbim.getpixel((col * CELL_W + (6 - x), y))
            if p == KEY: continue
            cell[y, x] = 1 if (p[0] > 200 and p[1] > 200) else 2
    return cell

cells_list, cell_id = [], {}
def cid(cell):
    key = cell.tobytes()
    if key not in cell_id:
        cell_id[key] = len(cells_list); cells_list.append(cell)
    return cell_id[key]

table = {}      # cp -> {form: [cell ids, logical order = rightmost first]}
for cp in sorted(S.L):
    join = S.L[cp][1]
    forms = {'D': ['i', 'f', 'n', 'm'], 'R': ['i', 'f'], 'U': ['i']}[join]
    table[cp] = {f: [cid(c) for c in reversed(render(cp, f))] for f in forms}
punct = {0x061F: flipped_cell(82), 0x060C: flipped_cell(79)}
for cp, cell in punct.items():
    table[cp] = {'i': [cid(cell)]}

n = len(cells_list)
if n > len(CODES):
    raise SystemExit('too many glyph cells: %d (max %d)' % (n, len(CODES)))
code_of = lambda i: CODES[i]

out = Image.new('P', (CELL_W * (ORIG_COLS + n), CELL_H * STYLES), key_idx)
out.putpalette(pal)
out.paste(im, (0, 0))
for g, cell in enumerate(cells_list):
    ox = (ORIG_COLS + g) * CELL_W
    for r, (oi, fi) in enumerate(styles):
        for y in range(CELL_H):
            for x in range(CELL_W):
                v = cell[y, x]
                if v:
                    out.putpixel((ox + x, r * CELL_H + y), fi if v == 1 else oi)
out.save(DST, optimize=True)

lines = ['// GENERATED by tools/gen_arabic_font.py - do not edit.',
         '#ifndef __ARABIC_GLYPHS_H__', '#define __ARABIC_GLYPHS_H__', '',
         '#define ARABIC_FIRST_COLUMN %d' % ORIG_COLS, '#define ARABIC_GLYPH_COUNT %d' % n, '',
         '// cp, join (0 none, 1 right-joining, 2 dual-joining), then the cell codes (logical order, 0 terminated) of the',
         '// isolated, final, initial and medial form',
         'struct ArabicLetter { unsigned short cp; unsigned char join; unsigned char form[4][4]; };',
         'static const ArabicLetter ARABIC_LETTERS[] = {']
for cp in sorted(table):
    f = table[cp]
    join = 0 if cp in punct else {'D': 2, 'R': 1, 'U': 0}[S.L[cp][1]]
    def fc(k):
        ids = f.get(k, [])
        return '{' + ','.join(['%d' % code_of(i) for i in ids] + ['0'] * (4 - len(ids))) + '}'
    lines.append('    { 0x%04X, %d, { %s, %s, %s, %s } },' % (cp, join, fc('i'), fc('f'), fc('n'), fc('m')))
lines += ['};', 'static const int ARABIC_LETTER_COUNT = sizeof(ARABIC_LETTERS) / sizeof(ARABIC_LETTERS[0]);', '', '#endif', '']
open(HDR, 'w').write('\n'.join(lines))
import json
json.dump({'count': n, 'codes': [code_of(i) for i in range(n)], 'cols': {code_of(i): ORIG_COLS + i for i in range(n)}},
          open('/home/claude/work/glyphs.json', 'w'))
print('cells', n, 'of', len(CODES), 'font size', out.size)
