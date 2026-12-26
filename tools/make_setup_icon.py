import math, os, sys
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'installer', 'res', 'app.ico')
SIZES = [256, 128, 64, 48, 32, 24, 16]
POINTS = 4
WARM, PALE, STRAND = (242, 178, 92), (233, 238, 245), (255, 234, 203)


def draw(size):
    k = 8 if size <= 64 else 4
    n = size * k
    im = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    radius = int(n * 0.2)
    for y in range(n):
        t = y / (n - 1)
        d.line([(0, y), (n, y)], fill=(int(5 + 10 * t), int(8 + 14 * t), int(13 + 20 * t), 255))
    mask = Image.new('L', (n, n), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, n - 1, n - 1], radius=radius, fill=255)
    im.putalpha(mask)
    small = size <= 32
    x0, x1, y0 = n * (0.13 if small else 0.16), n * (0.87 if small else 0.84), n * 0.39
    sag = n * 0.21

    def curve(t):
        return (x0 + (x1 - x0) * t, y0 + sag * math.sin(math.pi * t))

    strand = [curve(i / 80) for i in range(81)]
    at = [curve(i / (POINTS - 1)) for i in range(POINTS)]
    line = max(0.8 * k, n * 0.03)
    dot = max(1.25 * k, n * 0.058)
    you = dot * 1.12
    glow = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    g = ImageDraw.Draw(glow)
    g.line(strand, fill=WARM + (140,), width=int(line * 3))
    for x, y in at[:-1]:
        g.ellipse([x - dot * 1.9, y - dot * 1.9, x + dot * 1.9, y + dot * 1.9], fill=PALE + (70,))
    x, y = at[-1]
    g.ellipse([x - you * 2.2, y - you * 2.2, x + you * 2.2, y + you * 2.2], fill=WARM + (125,))
    glow = glow.filter(ImageFilter.GaussianBlur(n * 0.035))
    glow.putalpha(Image.composite(glow.getchannel('A'), Image.new('L', (n, n), 0), mask))
    im = Image.alpha_composite(im, glow)
    d = ImageDraw.Draw(im)
    d.line(strand, fill=STRAND + (255,), width=max(1, int(line)), joint='curve')
    for x, y in at[:-1]:
        d.ellipse([x - dot, y - dot, x + dot, y + dot], fill=PALE + (255,))
    x, y = at[-1]
    d.ellipse([x - you, y - you, x + you, y + you], fill=WARM + (255,))
    return im.resize((size, size), Image.LANCZOS)


def sheet(images):
    row = sum(SIZES) + 12 * (len(SIZES) + 1)
    grounds = [(18, 20, 24, 255), (96, 98, 102, 255), (236, 238, 240, 255)]
    big = [im.resize((im.width * 6, im.height * 6), Image.NEAREST) for im in images if im.width <= 32]
    out = Image.new('RGBA', (row, 280 * len(grounds) + 32 * 6 + 24), grounds[0])
    for i, ground in enumerate(grounds):
        ImageDraw.Draw(out).rectangle([0, i * 280, row, i * 280 + 279], fill=ground)
        x = 12
        for im in images:
            out.paste(im, (x, i * 280 + 268 - im.height), im)
            x += im.width + 12
    x = 12
    for im in big:
        out.paste(im, (x, 280 * len(grounds) + 12), im)
        x += im.width + 24
    return out


images = [draw(s) for s in SIZES]
if '--preview' in sys.argv:
    folder = sys.argv[sys.argv.index('--preview') + 1]
    os.makedirs(folder, exist_ok=True)
    images[0].save(os.path.join(folder, 'logo-256.png'))
    sheet(images).save(os.path.join(folder, 'logo-sizes.png'))
    print('pictures only, the icon is not changed:', os.path.normpath(folder))
else:
    images[0].save(OUT, format='ICO', sizes=[(s, s) for s in SIZES], append_images=images[1:])
    print('written', os.path.normpath(OUT), os.path.getsize(OUT), 'bytes')
    build = os.path.join(HERE, '..', 'installer', 'build')
    os.makedirs(build, exist_ok=True)
    images[0].save(os.path.join(build, 'icon-256.png'))
    sheet(images).save(os.path.join(build, 'icon-sizes.png'))
