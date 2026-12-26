import os, subprocess
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

OUT = os.path.dirname(os.path.abspath(__file__))
D = '/usr/share/fonts/truetype/dejavu/'
BOLD, REG = TTFont(D + 'DejaVuSansMono-Bold.ttf'), TTFont(D + 'DejaVuSansMono.ttf')
INK, LIME, LD, RED, ORG = '#14241a', '#8ee02a', '#5faa12', '#ff3327', '#ff9a1a'
NAVY, LEDGE, GREY, WORD, TAG = '#1a2046', '#2c3672', '#8c8a83', '#63b312', '#f08c12'

def text(font, s, x, y, size, fill, track=0):
    """Outline s with its baseline at (x, y); returns (svg, advance)."""
    gs, cmap, k = font.getGlyphSet(), font.getBestCmap(), size / font['head'].unitsPerEm
    d, adv = '', 0
    for ch in s:
        g = gs[cmap[ord(ch)]]
        pen = SVGPathPen(gs, ntos=lambda v: f'{v:.2f}'.rstrip('0').rstrip('.'))
        g.draw(TransformPen(pen, (k, 0, 0, -k, x + adv, y)))
        d += pen.getCommands()
        adv += g.width * k + track
    return f'<path fill="{fill}" d="{d}"/>', adv

def frog(cid='cut'):
    s = f'<clipPath id="{cid}"><rect x="0" y="0" width="256" height="214"/></clipPath>'
    s += f'<ellipse cx="128" cy="196" rx="98" ry="76" fill="{LIME}" clip-path="url(#{cid})"/>'
    for cx in (80, 176):
        s += f'<circle cx="{cx}" cy="122" r="42" fill="{LIME}"/><circle cx="{cx}" cy="120" r="29" fill="{RED}"/>'
        s += f'<ellipse cx="{cx}" cy="120" rx="7.5" ry="21" fill="{INK}"/><circle cx="{cx+9}" cy="108" r="5.5" fill="#fff"/>'
    s += f'<circle cx="118" cy="164" r="3.5" fill="{LD}"/><circle cx="138" cy="164" r="3.5" fill="{LD}"/>'
    s += f'<path d="M62 184 Q128 208 194 184" fill="none" stroke="{INK}" stroke-width="7" stroke-linecap="round"/>'
    for x0, sg in ((46, 1), (210, -1)):
        for i, dy in enumerate((2, -4, 2)):
            s += f'<circle cx="{x0 + sg*i*21}" cy="{212+dy}" r="11.5" fill="{ORG}"/>'
    return s

def square():
    s = '<clipPath id="sq"><rect x="16" y="16" width="224" height="224" rx="58"/></clipPath>'
    s += f'<g clip-path="url(#sq)"><rect x="16" y="16" width="224" height="224" fill="{NAVY}"/>'
    body = frog('sqcut').replace('height="214"', 'height="256"')
    toes = body.index(f'<circle cx="46"')
    return s + body[:toes] + f'<rect x="16" y="214" width="224" height="30" fill="{LEDGE}"/>' + body[toes:] + '</g>'

def wordmark(x, y, size, word, tag, tsize):
    a, w1 = text(BOLD, '-l', x, y, size, GREY)
    b, w2 = text(BOLD, 'ite', x + w1, y, size, word)
    # Specimen label under the wordmark
    h, pad, top = tsize * 2, tsize * 1.1, y + size * 0.27
    c, w3 = text(BOLD, 'FROG DNA, BASICALLY', x + pad, top + h / 2 + tsize * 0.365, tsize, NAVY, tsize * 0.1)
    w3 -= tsize * 0.1
    return a + b + f'<rect x="{x}" y="{top:.1f}" width="{w3 + 2 * pad:.1f}" height="{h}" rx="{h / 2}" fill="{tag}"/>' + c

TITLE = '-lite: frog DNA, basically'

def svg(w, h, body, vb=None, title='libite'):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{vb or f"0 0 {w} {h}"}" width="{w}" height="{h}" role="img" aria-label="{title}">'
            f'<title>{title}</title>{body}</svg>\n')

BARE = '26 50 204 204'
files = {
    'icon.svg': svg(256, 256, frog(), BARE),
    'favicon.svg': svg(32, 32, frog(), BARE),
    'icon-square.svg': svg(256, 256, square()),
    'wordmark.svg': svg(270, 130, wordmark(12, 68, 72.5, WORD, TAG, 16), title=TITLE),
    'logo.svg': svg(370, 170, f'<svg x="8" y="27" width="130" height="130" viewBox="{BARE}">{frog()}</svg>' +
                    wordmark(154, 96, 58, WORD, TAG, 13), title=TITLE),
}
# Social card: the frog peeks over a ledge that runs the width of the card
card = f'<rect width="1280" height="640" fill="{NAVY}"/><rect y="452" width="1280" height="188" fill="{LEDGE}"/>'
card += f'<svg x="96" y="109" width="420" height="420" viewBox="{BARE}">{frog()}</svg>'
card += wordmark(580, 296, 180, LIME, TAG, 34)
u, _ = text(REG, 'github.com/troglobit/libite', 584, 560, 30, '#8f9ad6')
files['social-preview.svg'] = svg(1280, 640, card + u, title=TITLE)
for n, s in files.items():
    open(f'{OUT}/{n}', 'w').write(s)

def png(src, w, dst, h=None):
    subprocess.run(['rsvg-convert', '-w', str(w), '-h', str(h or w), f'{OUT}/{src}', '-o', f'{OUT}/{dst}'], check=True)
png('favicon.svg', 16, 'favicon-16.png'); png('favicon.svg', 32, 'favicon-32.png'); png('favicon.svg', 48, 'favicon-48.png')
png('icon.svg', 180, 'icon-180.png'); png('icon.svg', 256, 'icon-256.png'); png('icon.svg', 512, 'icon-512.png')
png('icon-square.svg', 512, 'icon-square-512.png')
png('logo.svg', 740, 'logo-2x.png', 340)
png('social-preview.svg', 1280, 'social-preview-1280x640.png', 640)
subprocess.run(['magick'] + [f'{OUT}/favicon-{s}.png' for s in (16, 32, 48)] + [f'{OUT}/favicon.ico'], check=True)
os.remove(f'{OUT}/favicon-48.png')
