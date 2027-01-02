"""Build the Manuals & controls page from the same PDFs that Pages serves."""
from base64 import b64encode
from io import BytesIO
from pathlib import Path

import pymupdf
from PIL import Image, ImageFilter, ImageOps

ROOT = Path(__file__).resolve().parents[1]
DOCUMENTS = (
    ('MBV-1-controls.pdf', 'Control map', 'Panel',
     'Find each button and knob. Check what SEL does on the page you’re using.',
     ('stomp', '#3a0c29', '#8a2548', '#cc4861'), (0, 1)),
    ('MBV-1-quick-start.pdf', 'Quick start', 'First session',
     'Solo the guitar, record a loop and save your first take.',
     ('petals', '#14313c', '#255764', '#519391'), (0, 1)),
    ('MBV-1.pdf', 'Manual', 'In depth',
     'Explore all six tracks, split the pedalboard and connect a MIDI controller.',
     ('wash', '#270e2a', '#701745', '#ab3c72'), (7, 12)),
)


def encode(image, fmt='JPEG'):
    data = BytesIO()
    image.save(data, fmt, quality=91)
    return b64encode(data.getvalue()).decode('ascii')


def texture(name, low, mid, high, size=(860, 550), focus=(.5, .5)):
    with Image.open(ROOT / (name+'.png')) as source:
        img = ImageOps.fit(source.convert('L'), size, centering=focus)
    return encode(ImageOps.colorize(img, low, high, mid))


def cover(pdf, pages):
    """Stack two real page renders, with separate layouts for landscape and portrait."""
    front, back = pages
    if pdf[front].rect.width > pdf[front].rect.height:
        layout = [(back, 385, 490, 277, -6), (front, 385, 404, 281, 5)]
    else:
        layout = [(back, 407, 549, 276, -6), (front, 438, 368, 277, 5)]
    art = Image.new('RGBA', (900, 560))
    for index, height, cx, cy, angle in layout:
        page = pdf[index]
        scale = height / page.rect.height
        pix = page.get_pixmap(matrix=pymupdf.Matrix(scale, scale))
        img = Image.frombytes('RGB', (pix.width, pix.height), pix.samples)
        img = ImageOps.expand(img, border=2, fill='#baa9a7').convert('RGBA')
        img = img.rotate(angle, Image.Resampling.BICUBIC, expand=True)
        x, y = round(cx-img.width/2), round(cy-img.height/2)
        shadow = Image.new('RGBA', art.size)
        shadow.paste((12, 1, 13, 195), (x+9, y+13, x+9+img.width, y+13+img.height), img.getchannel('A'))
        art.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(12)))
        art.alpha_composite(img, (x, y))
    return encode(art, 'WEBP')


def render(dest, tag):
    html = (ROOT / 'web/manuals.html').read_text(encoding='utf8')
    for weight in ('Medium', 'Bold'):
        font = ROOT / f'base/assets/fonts/BarlowSemiCondensed-{weight}.ttf'
        html = html.replace(f'@@{weight}@@', b64encode(font.read_bytes()).decode('ascii'))
    # Isolate the cream wordmark from the crimson boot plate.
    with Image.open(dest / 'card.png') as card:
        mark = card.convert('RGB').crop((22, 92, 218, 148))
    logo = Image.new('RGBA', mark.size, '#fff4e5')
    logo.putalpha(mark.getchannel('G').point(lambda v: min(255, max(0, int((v-114)*2.12)))))
    hero = texture('offset', '#150417', '#9b0a47', '#fa2568', (2200, 545), (.5, .36))
    html = html.replace('@@logo@@', encode(logo, 'PNG')).replace('@@hero@@', hero).replace('@@tag@@', tag)
    cards = []
    for i, (name, title, section, description, palette, pages) in enumerate(DOCUMENTS, 1):
        with pymupdf.open(dest / name) as pdf:
            count = len(pdf)
            image = cover(pdf, pages)
        cards.append(f'''<article>
  <a class="print" href="{name}" target="_blank" rel="noopener" aria-label="Open {title}" style="--texture:url(data:image/jpeg;base64,{texture(*palette)})">
    <img src="data:image/webp;base64,{image}" alt="">
  </a>
  <div class="description">
    <div class="meta"><span>{i:02} / {section}</span><span>{count} pages · PDF</span></div>
    <h2>{title}</h2><p class="copy">{description}</p>
  </div>
  <div class="buttons">
    <a class="open" href="{name}" target="_blank" rel="noopener" aria-label="Read {title}">Open PDF <svg><use href="#out"/></svg></a>
    <a class="download" href="{name}" download="{name}" aria-label="Download {title}">Download <svg><use href="#down"/></svg></a>
  </div>
</article>''')
    html = html.replace('@@guides@@', '\n'.join(cards))
    if '@@' in html:
        raise ValueError('Unresolved placeholder in manuals.html')
    (dest / 'manuals.html').write_text(html, encoding='utf8')
