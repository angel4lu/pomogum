"""Makes the app icons from logo.png, where one pixel is one pixel of the drawing:  python3 tools/icons/make.py"""
import os

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '../../assets/icons')
logo = Image.open(HERE + '/logo.png').convert('RGBA')
for size in (128, 256, 512):
    width = round(size * .98)              # nearly the whole width, like other apps
    height = round(width * logo.height / logo.width)
    large = logo.resize((logo.width * 40, logo.height * 40), Image.NEAREST).resize((width, height), Image.BOX)
    icon = Image.new('RGBA', (size, size))
    icon.alpha_composite(large, ((size - width) // 2, (size - height) // 2))
    icon.save(f'{OUT}/{size}x{size}/io.github.pomogum.Pomogum.png', optimize=True)

# The panel gives every icon a square. There the logo is a little rounder, to be taller: three rows more, two columns less.
rows = list(range(19)) + [18] * 3 + list(range(19, logo.height))
columns = [x for x in range(logo.width) if x not in (22, 25)]
panel = Image.new('RGBA', (len(columns), len(rows)))
for y, row in enumerate(rows):
    for x, column in enumerate(columns):
        panel.putpixel((x, y), logo.getpixel((column, row)))
panel.resize((panel.width * 10, panel.height * 10), Image.NEAREST).save(OUT + '/panel.png', optimize=True)
