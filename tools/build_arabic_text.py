#!/usr/bin/env python3
"""Builds app/src/main/assets/data/texts/arabic.txt from tools/arabic_text/*.txt.
Each translation line corresponds to the same line of english.txt. Where the English line uses a run of
3+ spaces to place text on later columns/lines of the dialogue box, the Arabic line has a '|' separator;
the script pads the Arabic with spaces so that every segment starts at exactly the same box position
as in the English line (box = 48 columns, same word wrapping as the game)."""
import glob, os, re, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EN = os.path.join(ROOT, 'app/src/main/assets/data/texts/english.txt')
OUT = os.path.join(ROOT, 'app/src/main/assets/data/texts/arabic.txt')
NB = 48
TXT = os.path.join(ROOT, 'app/src/main/cpp/game/engine/texts')
HELPER = '/tmp/znsq_shape_helper'
subprocess.check_call(['g++', '-std=c++11', '-I' + TXT, os.path.join(ROOT, 'tools/shape_helper.cpp'),
                       os.path.join(TXT, 'ArabicShaper.cpp'), '-o', HELPER])
_cache = {}
def cells(text):
    """the text as the game will see it: one 'x' per glyph cell (a letter can take 2-3 cells), spaces kept, tags kept"""
    if text not in _cache:
        r = subprocess.run([HELPER], input=(text + '\n').encode('utf-8'), capture_output=True).stdout.decode().strip()
        raw = bytes.fromhex(r).decode('latin-1')
        _cache[text] = ''.join(' ' if ch == ' ' else ('x' if ch != '[' and ch != ']' else ch) for ch in raw) if '[' not in raw else None
        if _cache[text] is None:       # keep tags intact: replace only visible chars
            out, intag = [], False
            for ch in raw:
                if ch == '[': intag = True; out.append(ch)
                elif ch == ']': intag = False; out.append(ch)
                elif intag: out.append(ch)
                else: out.append(' ' if ch == ' ' else 'x')
            _cache[text] = ''.join(out)
    return _cache[text]

def place(text):
    """positions (line*NB+col) of every visible char, like Text::displayBox; tags are zero width"""
    vis = re.sub(r'\[[^\]]*\]', '', text)
    pos = []
    row = line = 0
    new_word = True
    for i, ch in enumerate(vis):
        if ch == ' ':
            if row + 1 > NB:
                row = 0; line += 1
            new_word = True
        elif new_word:
            j = i
            while j < len(vis) and vis[j] != ' ':
                j += 1
            size = max(j - i, 1)
            if row + size > NB:
                row = 0; line += 1
            new_word = False
        if row == 0 and ch == ' ' and i + 1 < len(vis) and vis[i + 1] != ' ':
            pos.append(None); row -= 1
        else:
            pos.append(line * NB + row)
        row += 1
    return pos

def seg_starts(text, segs):
    """index (in visible chars) of the first char of each segment"""
    idx, out = 0, []
    for s in segs:
        out.append(idx)
        idx += len(re.sub(r'\[[^\]]*\]', '', s))
    return out

en_lines = open(EN, 'rb').read().decode('latin-1').split('\n')
if en_lines and en_lines[-1] == '':
    en_lines.pop()
files = sorted(glob.glob(os.path.join(ROOT, 'tools/arabic_text/*.txt')))
ar = []
for f in files:
    part = open(f, encoding='utf-8').read().split('\n')
    if part and part[-1] == '':
        part.pop()
    ar += part
while ar and ar[-1] == '':
    ar.pop()
errors = 0
if len(ar) != len(en_lines):
    print('LINE COUNT: english %d, arabic %d' % (len(en_lines), len(ar)))
    errors += 1
out = []
for n, e in enumerate(en_lines):
    a = ar[n] if n < len(ar) else ''
    esegs = re.split(r' {3,}', e)
    asegs = a.split('|')
    if len(esegs) != len(asegs):
        print('line %d: english has %d segments, arabic %d\n  EN: %s\n  AR: %s' % (n + 1, len(esegs), len(asegs), e[:80], a[:80]))
        errors += 1
        out.append(a.replace('|', ' ')); continue
    if len(esegs) == 1:
        out.append(a); continue
    # English target positions (strip the space runs between segments)
    epos = place(e)
    # visible index of each english segment start
    vis_e = re.sub(r'\[[^\]]*\]', '', e)
    starts_e, k = [], 0
    for m in re.finditer(r' {3,}', e):
        pass
    # recompute start indices on the visible string
    parts = re.split(r'( {3,})', vis_e)
    k = 0; starts_e = []
    for p in parts:
        if not re.fullmatch(r' {3,}', p):
            starts_e.append(k)
        k += len(p)
    targets = [epos[s] if s < len(epos) else None for s in starts_e]
    built = asegs[0]
    built_c = cells(asegs[0])
    for si in range(1, len(asegs)):
        if targets[si] is None or asegs[si] == '':
            built = built + '   ' + asegs[si]; built_c += '   ' + cells(asegs[si]); continue
        best = None
        seg_c = cells(asegs[si])
        for pad in range(1, 400):
            cand = built_c + ' ' * pad + seg_c
            p = place(cand)
            first = len(re.sub(r'\[[^\]]*\]', '', built_c)) + pad
            if first >= len(p) or p[first] is None:
                continue
            if p[first] == targets[si]:
                best = pad; break
            if p[first] > targets[si]:
                break
        if best is None:
            print('line %d: cannot align segment %d (target %d)\n  AR: %s' % (n + 1, si + 1, targets[si], a[:80]))
            errors += 1
            best = 3
        built = built + ' ' * best + asegs[si]
        built_c = built_c + ' ' * best + seg_c
    out.append(built)
if errors:
    print('ERRORS:', errors)
    if '--force' not in sys.argv:
        sys.exit(1)
open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
print('wrote', OUT, len(out), 'lines')
