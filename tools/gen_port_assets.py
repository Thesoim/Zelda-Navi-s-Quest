#!/usr/bin/env python3
"""
Zelda Navi's Quest - Android port (The Soim)
Generates the port-only assets (button icons, Telegram icon, pre-rendered UI texts, launcher icons).

 * Button icons are cropped from the game's OWN sprite sheets so they match the original art.
 * UI texts are pre-rendered (shaped + bidi-ordered) so Arabic RTL is exact and no text stack is needed at runtime.
Usage:  python3 tools/gen_port_assets.py <game-data-dir> <repo-root>
"""
import os, sys, json
from PIL import Image, ImageDraw, ImageFont

DATA = sys.argv[1] if len(sys.argv) > 1 else 'app/src/main/assets/data'
ROOT = sys.argv[2] if len(sys.argv) > 2 else '.'
OUT = os.path.join(ROOT, 'app/src/main/assets/port')
HERE = os.path.dirname(os.path.abspath(__file__))
os.makedirs(OUT, exist_ok=True)

KEY = (0, 0, 255)
def load_keyed(path):
    im = Image.open(os.path.join(DATA, path)).convert('RGBA')
    px = im.load()
    for y in range(im.height):
        for x in range(im.width):
            if px[x, y][:3] == KEY:
                px[x, y] = (0, 0, 0, 0)
    return im

# ---------------------------------------------------------------- palette (taken from the game's frames)
OUTLINE = (0, 0, 0, 255)
TAN = (239, 195, 140, 255)
TAN_D = (206, 154, 107, 255)
GREEN_D = (74, 97, 74, 255)
GREEN_L = (99, 121, 99, 255)
CREAM = (255, 243, 181, 255)
WHITE = (248, 248, 248, 255)
BLUE_L = (140, 170, 230, 255)
GOLD = (232, 184, 32, 255)
GOLD_D = (160, 104, 16, 255)
RED = (200, 40, 40, 255)

def outline(img, color=OUTLINE):
    """add a 1px outline around opaque pixels (4-neighbourhood)"""
    w, h = img.size
    out = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    src = img.load(); dst = out.load()
    for y in range(h):
        for x in range(w):
            if src[x, y][3] > 0:
                dst[x, y] = src[x, y]
            else:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h and src[nx, ny][3] > 0:
                        dst[x, y] = color
                        break
    return out

def canvas(): return Image.new('RGBA', (16, 16), (0, 0, 0, 0))

def ic_sword():
    im = canvas(); d = ImageDraw.Draw(im)
    d.line([(12, 2), (5, 9)], fill=WHITE, width=2)           # blade
    d.line([(13, 2), (6, 9)], fill=BLUE_L, width=1)
    d.line([(3, 7), (8, 12)], fill=GOLD, width=2)            # guard
    d.line([(5, 10), (2, 13)], fill=GOLD_D, width=2)         # grip
    d.point([(2, 14)], fill=GOLD)
    return outline(im)

def ic_talk():
    im = canvas(); d = ImageDraw.Draw(im)
    d.rectangle([1, 2, 14, 10], fill=WHITE)
    d.polygon([(4, 10), (4, 14), (8, 10)], fill=WHITE)
    for x in (4, 7, 10):
        d.rectangle([x, 5, x + 1, 6], fill=GREEN_D)
    return outline(im)

def ic_map():
    im = canvas(); d = ImageDraw.Draw(im)
    d.rectangle([2, 2, 13, 13], fill=CREAM)
    d.line([(6, 2), (6, 13)], fill=TAN_D); d.line([(10, 2), (10, 13)], fill=TAN_D)
    d.line([(4, 10), (7, 6)], fill=RED); d.line([(7, 10), (4, 6)], fill=RED)
    return outline(im)

def ic_menu():
    im = canvas(); d = ImageDraw.Draw(im)
    d.rectangle([2, 2, 13, 13], fill=TAN)
    for y in (4, 7, 10):
        d.rectangle([4, y, 11, y + 1], fill=GREEN_D)
    return outline(im)

def ic_help():
    im = canvas(); d = ImageDraw.Draw(im)
    d.ellipse([1, 1, 14, 14], fill=BLUE_L)
    d.rectangle([6, 4, 9, 5], fill=WHITE); d.rectangle([9, 5, 10, 7], fill=WHITE)
    d.rectangle([7, 8, 8, 9], fill=WHITE); d.rectangle([7, 11, 8, 12], fill=WHITE)
    return outline(im)

def ic_pause():
    im = canvas(); d = ImageDraw.Draw(im)
    d.rectangle([3, 3, 6, 12], fill=WHITE); d.rectangle([9, 3, 12, 12], fill=WHITE)
    return outline(im)

def crop(sheet, x, y, w=16, h=16):
    c = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    c.paste(sheet.crop((x, y, x + w, y + h)), ((16 - w) // 2, (16 - h) // 2))
    return c

def crop_status(sheet, x):
    # HUD spell icons: keep the picture, drop the baked-in level digits (bottom rows) and the black backdrop
    c = sheet.crop((x, 55, x + 16, 55 + 11))
    px = c.load()
    for yy in range(c.height):
        for xx in range(c.width):
            if px[xx, yy][:3] == (0, 0, 0):
                px[xx, yy] = (0, 0, 0, 0)
    out = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    out.paste(c, (0, 2))
    return outline(out)

items = load_keyed('images/items/items.png')
status = load_keyed('images/status/status.png')
fairy = load_keyed('images/menus/fee.png')

ICONS = [
    ('sword', ic_sword()), ('item', crop(items, 64, 32)), ('carry', crop(items, 64, 0)), ('talk', ic_talk()),
    ('run', crop(items, 80, 96)), ('heal', crop_status(status, 0)), ('attack', crop_status(status, 16)),
    ('defense', crop_status(status, 32)), ('ulti', crop_status(status, 116)), ('menu', ic_menu()),
    ('map', ic_map()), ('barter', crop(items, 96, 0)), ('oni', crop(items, 128, 0)), ('help', ic_help()),
    ('pause', ic_pause()), ('navi', fairy),
]
atlas = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
for i, (_, im) in enumerate(ICONS):
    atlas.paste(im, ((i % 4) * 16, (i // 4) * 16))
atlas.save(os.path.join(OUT, 'icons.png'))
open(os.path.join(OUT, 'icons.txt'), 'w').write('\n'.join(n for n, _ in ICONS) + '\n')

# ---------------------------------------------------------------- button bases (same palette as the game's frames)
def round_button(size, pressed):
    S = 4
    im = Image.new('RGBA', (size * S, size * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    r = size * S
    d.ellipse([0, 0, r - 1, r - 1], fill=OUTLINE)
    d.ellipse([S * 2, S * 2, r - 1 - S * 2, r - 1 - S * 2], fill=CREAM if pressed else TAN)
    d.ellipse([S * 4, S * 4, r - 1 - S * 4, r - 1 - S * 4], fill=GREEN_L if pressed else GREEN_D)
    im = im.resize((size, size), Image.NEAREST)
    px = im.load()
    for y in range(size):                         # hard 1-bit alpha (pixel art)
        for x in range(size):
            c = px[x, y]
            px[x, y] = c[:3] + (255 if c[3] > 127 else 0,)
    return im
round_button(48, False).save(os.path.join(OUT, 'btn_up.png'))
round_button(48, True).save(os.path.join(OUT, 'btn_down.png'))

def stick_base(size):
    S = 4
    im = Image.new('RGBA', (size * S, size * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    r = size * S
    d.ellipse([0, 0, r - 1, r - 1], fill=OUTLINE)
    d.ellipse([S * 2, S * 2, r - 1 - S * 2, r - 1 - S * 2], fill=TAN_D)
    d.ellipse([S * 4, S * 4, r - 1 - S * 4, r - 1 - S * 4], fill=GREEN_D)
    im = im.resize((size, size), Image.NEAREST); px = im.load()
    for y in range(size):
        for x in range(size):
            c = px[x, y]; px[x, y] = c[:3] + (255 if c[3] > 127 else 0,)
    return im
stick_base(96).save(os.path.join(OUT, 'stick_base.png'))
knob = round_button(40, False); knob.save(os.path.join(OUT, 'stick_knob.png'))

# ---------------------------------------------------------------- Telegram icon (uploaded pixel-art, one block = one pixel)
tg_src = os.path.join(HERE, 'telegram_source.png')
if os.path.exists(tg_src):
    tg = Image.open(tg_src).convert('RGBA')
    tg = tg.resize((50, 50), Image.BOX)
    px = tg.load()
    for y in range(50):
        for x in range(50):
            c = px[x, y]; px[x, y] = c[:3] + (255 if c[3] > 127 else 0,)
    tg.save(os.path.join(OUT, 'telegram.png'))

# ---------------------------------------------------------------- UI texts
STR = {
 'en': {
  'settings': 'Settings', 'credits': 'Port Credits', 'port_by': "Port By: The Soim", 'release': 'Release: v1.0.0',
  'touch_controls': 'Touch Controls', 'opacity': 'Opacity', 'size': 'Size', 'edit_layout': 'Edit Layout',
  'reset_layout': 'Reset Layout', 'autosave': 'Autosave', 'filter': 'Screen Filter', 'filter_sharp': 'Sharp',
  'filter_pixel': 'Pixel Perfect', 'on': 'On', 'off': 'Off', 'back': 'Back', 'done': 'Done',
  'edit_hint': 'Drag buttons to move them', 'edit_hint2': 'Pinch a button to resize it',
  'credits_title': 'Port Credits', 'cr_port': 'Port By: The Soim', 'cr_telegram': 'Telegram: t.me/thesoim',
  'cr_game': "Zelda Navi's Quest", 'cr_creator': 'Game by Vincent Jouillat (Zeldaroth)',
  'cr_vita': 'PS Vita port: usineur', 'cr_pm': 'PortMaster build: Tekkenfede',
  'cr_libs': 'SDL2 - SDL2 image - SDL2 mixer - libxmp', 'cr_version': 'Release: v1.0.0',
 },
 'ar': {
  'settings': 'الإعدادات', 'credits': 'حقوق البورت', 'port_by': 'Port By: The Soim', 'release': 'Release: v1.0.0',
  'touch_controls': 'أزرار اللمس', 'opacity': 'الشفافية', 'size': 'الحجم', 'edit_layout': 'تحريك الأزرار',
  'reset_layout': 'إعادة الوضع الافتراضي', 'autosave': 'الحفظ التلقائي', 'filter': 'فلتر الشاشة', 'filter_sharp': 'حاد',
  'filter_pixel': 'بكسل دقيق', 'on': 'تشغيل', 'off': 'إيقاف', 'back': 'رجوع', 'done': 'تم',
  'edit_hint': 'اسحب الأزرار لتحريكها', 'edit_hint2': 'اضغط بإصبعين على زر لتغيير حجمه',
  'credits_title': 'حقوق البورت', 'cr_port': 'Port By: The Soim', 'cr_telegram': 'Telegram: t.me/thesoim',
  'cr_game': "Zelda Navi's Quest", 'cr_creator': 'تأليف اللعبة: Vincent Jouillat (Zeldaroth)',
  'cr_vita': 'بورت PS Vita: usineur', 'cr_pm': 'نسخة PortMaster: Tekkenfede',
  'cr_libs': 'SDL2 - SDL2 image - SDL2 mixer - libxmp', 'cr_version': 'Release: v1.0.0',
 },
 'ru': {
  'settings': 'Настройки', 'credits': 'Авторы порта', 'port_by': 'Port By: The Soim', 'release': 'Release: v1.0.0',
  'touch_controls': 'Сенсорное управление', 'opacity': 'Прозрачность', 'size': 'Размер', 'edit_layout': 'Расположение кнопок',
  'reset_layout': 'Сбросить расположение', 'autosave': 'Автосохранение', 'filter': 'Фильтр экрана', 'filter_sharp': 'Резкий',
  'filter_pixel': 'Пиксель в пиксель', 'on': 'Вкл', 'off': 'Выкл', 'back': 'Назад', 'done': 'Готово',
  'edit_hint': 'Перетаскивайте кнопки', 'edit_hint2': 'Сведите пальцы на кнопке для размера',
  'credits_title': 'Авторы порта', 'cr_port': 'Port By: The Soim', 'cr_telegram': 'Telegram: t.me/thesoim',
  'cr_game': "Zelda Navi's Quest", 'cr_creator': 'Игра: Vincent Jouillat (Zeldaroth)',
  'cr_vita': 'Порт для PS Vita: usineur', 'cr_pm': 'Сборка PortMaster: Tekkenfede',
  'cr_libs': 'SDL2 - SDL2 image - SDL2 mixer - libxmp', 'cr_version': 'Release: v1.0.0',
 },
}
GLYPH_ORDER = {}
def build_glyph_map():
    m = {}
    for i, c in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ'): m[c] = i
    for i, c in enumerate('abcdefghijklmnopqrstuvwxyz'): m[c] = 26 + i
    for i, c in enumerate('0123456789'): m[c] = 52 + i
    for c, i in {'-': 77, '.': 78, ',': 79, "'": 80, '!': 81, '?': 82, ':': 83, '%': 84, '(': 85, ')': 86, '/': 87}.items(): m[c] = i
    return m
GMAP = build_glyph_map()
font_img = load_keyed('images/texts/font.png')      # 8x16 cells, row 0 = white style, advance (wSpace) = 6

def render_game_font(text):
    adv, gw, gh = 6, 8, 16
    w = adv * (len(text) - 1) + gw + 1
    im = Image.new('RGBA', (w, gh), (0, 0, 0, 0))
    for i, ch in enumerate(text):
        if ch == ' ': continue
        gx = GMAP[ch] * gw
        g = font_img.crop((gx, 0, gx + gw, gh))
        im.alpha_composite(g, (i * adv, 0))
    return im.crop(im.getbbox()) if im.getbbox() else im

def render_ttf(text, fontpath, size, rtl):
    f = ImageFont.truetype(fontpath, size, layout_engine=ImageFont.Layout.RAQM)
    probe = Image.new('L', (1, 1)); d = ImageDraw.Draw(probe)
    kw = dict(direction='rtl', language='ar') if rtl else dict(language='ru')
    box = d.textbbox((0, 0), text, font=f, **kw)
    w, h = box[2] - box[0] + 4, box[3] - box[1] + 4
    mask = Image.new('L', (w, h), 0); dm = ImageDraw.Draw(mask)
    dm.text((2 - box[0], 2 - box[1]), text, font=f, fill=255, **kw)
    mask = mask.point(lambda v: 255 if v > 110 else 0)           # 1-bit, pixel-art look
    body = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    body.paste(Image.new('RGBA', (w, h), WHITE), mask=mask)
    ol = Image.new('RGBA', (w + 2, h + 2), (0, 0, 0, 0)); ol.paste(body, (1, 1))
    ol = outline(ol, (0, 0, 112, 255))
    return ol.crop(ol.getbbox())

for lang, table in STR.items():
    rows = []
    for key, text in table.items():
        if lang == 'en' or key in ('port_by', 'release', 'cr_port', 'cr_telegram', 'cr_game', 'cr_libs', 'cr_version'):
            try:
                img = render_game_font(text)
            except KeyError:
                img = render_ttf(text, os.path.join(HERE, 'PressStart2P-Regular.ttf'), 8, False)
        elif lang == 'ar':
            img = render_ttf(text, os.path.join(HERE, 'NotoKufiArabic.ttf'), 14, True)
        else:
            img = render_ttf(text, os.path.join(HERE, 'PressStart2P-Regular.ttf'), 8, False)
        rows.append((key, img))
    W = max(i.width for _, i in rows) + 2
    H = sum(i.height + 2 for _, i in rows)
    sheet = Image.new('RGBA', (W, H), (0, 0, 0, 0)); idx = []
    y = 0
    for key, img in rows:
        sheet.paste(img, (0, y)); idx.append('%s %d %d %d %d' % (key, 0, y, img.width, img.height)); y += img.height + 2
    sheet.save(os.path.join(OUT, 'ui_%s.png' % lang))
    open(os.path.join(OUT, 'ui_%s.txt' % lang), 'w').write('\n'.join(idx) + '\n')
    print(lang, sheet.size, len(rows), 'strings')

# ---------------------------------------------------------------- digits (+ '%') from the game's own font, for values
digits = Image.new('RGBA', (8 * 11, 16), (0, 0, 0, 0))
for i, ch in enumerate('0123456789%'):
    gx = GMAP[ch] * 8
    digits.alpha_composite(font_img.crop((gx, 0, gx + 8, 16)), (i * 8, 0))
digits.save(os.path.join(OUT, 'digits.png'))

# ---------------------------------------------------------------- launcher icons from the supplied cover art
cover = os.path.join(HERE, 'cover_source.png')
if os.path.exists(cover):
    c = Image.open(cover).convert('RGBA')
    for name, px in (('mdpi', 48), ('hdpi', 72), ('xhdpi', 96), ('xxhdpi', 144), ('xxxhdpi', 192)):
        d = os.path.join(ROOT, 'app/src/main/res/mipmap-' + name); os.makedirs(d, exist_ok=True)
        icon = c.resize((px, px), Image.LANCZOS)
        icon.save(os.path.join(d, 'ic_launcher.png')); icon.save(os.path.join(d, 'ic_launcher_round.png'))
print('assets written to', OUT)
