"""Makes the pictures of the README. Run tools/readme/make.sh, which calls this file.

    pictures.py WORK OUT

WORK holds recording-light/, recording-dark/ (from record.sh) and sprites/ (from sprites.cpp).
Every picture is made in a light and a dark version, at twice its shown size, so that the pixels
stay sharp on fine screens. The README shows each picture at half its real width.
"""
import glob
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WORK, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)

FINE = 2                                   # real pixels per shown pixel
KEY = (0, 255, 0)                          # the desktop behind the recorded app
PINK, WHITE = (255, 157, 187), (255, 255, 255)
LOOKS = {                                  # the colours of the app: src/art/BunnyArt.cpp and qml/controls/Style.qml
    'light': dict(fur=(255, 255, 255), ink=(64, 57, 92), tint=(250, 221, 230), word=(64, 57, 92)),
    'dark': dict(fur=(198, 194, 203), ink=(58, 52, 80), tint=(217, 179, 192), word=(198, 194, 203)),
}
RECORDED = {                               # every colour the recorded app can show
    'light': [KEY, (255, 255, 255), (64, 57, 92), (250, 221, 230), PINK],
    'dark': [KEY, (198, 194, 203), (58, 52, 80), (217, 179, 192), PINK, (255, 255, 255), (250, 221, 230)],
}
VT323 = ImageFont.truetype(ROOT + '/assets/fonts/VT323-Regular.ttf', 20)            # its pixel size
SILKSCREEN = ImageFont.truetype(ROOT + '/assets/fonts/Silkscreen-Regular.ttf', 8)   # its pixel size
GREY = np.array([299, 587, 114]) / 1000


def bigger(image, times):
    return image.resize((image.width * times, image.height * times), Image.NEAREST)


def save(image, name):
    bigger(image, FINE).save(f'{OUT}/{name}.png', optimize=True)


def save_moving(frames, times, name):
    """Saves see-through pictures as one GIF. `times` is how long each one stays, in milliseconds."""
    kept, stays = [frames[0]], [times[0]]
    for frame, time in zip(frames[1:], times[1:]):
        if frame.tobytes() == kept[-1].tobytes():
            stays[-1] += time
        else:
            kept.append(frame)
            stays.append(time)
    pixels = [np.asarray(bigger(f, FINE)) for f in kept]
    colours = sorted({tuple(c) for p in pixels for c in np.unique(p[p[:, :, 3] > 0][:, :3], axis=0)})
    palette = [KEY] + colours              # the first colour is the see-through one
    out = []
    for p in pixels:
        index = np.zeros(p.shape[:2], np.uint8)
        for i, colour in enumerate(colours, 1):
            index[(p[:, :, :3] == colour).all(-1) & (p[:, :, 3] > 0)] = i
        image = Image.fromarray(index, 'P')
        image.putpalette(sum(palette, ()))
        out.append(image)
    out[0].save(f'{OUT}/{name}.gif', save_all=True, append_images=out[1:], duration=stays, loop=0,
                transparency=0, disposal=2, optimize=False)


def text(words, colour, font=VT323, times=1):
    mask = Image.new('L', (int(font.getlength(words)) + 4, 30))
    draw = ImageDraw.Draw(mask)
    draw.fontmode = '1'                    # whole pixels, no smoothing
    draw.text((1, 2), words, font=font, fill=255)
    mask = mask.crop(mask.getbbox())
    image = Image.new('RGBA', mask.size, colour + (0,))
    image.putalpha(mask)
    return bigger(image, times)


def button(label, look, pink=False):
    c = LOOKS[look]
    words = text(label, LOOKS['light']['ink'] if pink else c['ink'])
    width = words.width + 36
    width += -width % 4
    image = Image.new('RGBA', (width, 36), c['ink'] + (255,))
    ImageDraw.Draw(image).rectangle((4, 4, width - 5, 31), fill=(PINK if pink else c['fur']) + (255,))
    lower = 1 if any(letter in label for letter in 'gpy') else 0
    image.alpha_composite(words, ((width - words.width) // 2, (36 - words.height) // 2 + lower))
    return image


def label(left, right, look):
    c = LOOKS[look]
    a, b = text(left, LOOKS['dark']['fur'] if look == 'dark' else c['fur']), text(right, LOOKS['light']['ink'])
    wa, wb = a.width + 20, b.width + 20
    image = Image.new('RGBA', (wa + wb, 28), c['ink'] + (255,))
    ImageDraw.Draw(image).rectangle((wa, 4, wa + wb - 5, 23), fill=PINK + (255,))
    image.alpha_composite(a, (10, (28 - a.height) // 2))
    image.alpha_composite(b, (wa + 8, (28 - b.height) // 2))
    return image


def gum(look):
    rows = ['..###..', '.#ppp#.', '#pwppp#', '#ppppp#', '#ppppp#', '.#ppp#.', '..###..']
    image = Image.new('RGBA', (7, 7))
    for y, row in enumerate(rows):
        for x, letter in enumerate(row):
            if letter != '.':
                image.putpixel((x, y), {'#': LOOKS[look]['ink'], 'p': PINK, 'w': WHITE}[letter] + (255,))
    return bigger(image, 4)


def session(look):
    """Turns the recording into see-through pictures of one whole session, and says how long each one stays."""
    files = sorted(glob.glob(f'{WORK}/recording-{look}/*.png'))
    at = np.array([int(os.path.basename(f)[:6]) for f in files])
    colours = np.array(RECORDED[look], np.int32)
    light = colours @ GREY

    def load(file):
        return np.asarray(Image.open(file).convert('RGB'))[4:]

    def exact(pixels):
        """The screen draws letters with coloured edges. This gives every pixel one of the app's own colours."""
        away = ((pixels[:, :, None, :].astype(np.int32) - colours[None, None]) ** 2).sum(-1)
        index = away.argmin(-1).astype(np.uint8)
        unsure = away.min(-1) > 300
        grey = pixels.astype(np.int32) @ GREY
        for y, x in zip(*np.where(unsure)):
            box = (slice(max(0, y - 3), y + 4), slice(max(0, x - 3), x + 4))
            near = index[box][~unsure[box]]
            near = near[near != 2]
            behind = np.bincount(near).argmax() if len(near) else 1
            index[y, x] = 2 if grey[y, x] < (light[2] + light[behind]) / 2 else behind    # 2 is the ink
        return index

    first = load(files[0])
    start = next(t for f, t in zip(files, at) if t >= 600 and (load(f)[120:200] != first[120:200]).any())
    # slow while the bubble grows, every step at the end and during the pop
    moments = [(at[0], 800)] + [(start + t, 80) for t in range(0, 23000, 400)] \
        + [(start + t, 80) for t in range(23000, 24900, 80)] + [(start + t, 50) for t in range(24900, 26300, 50)]
    frames = [exact(load(files[int(np.abs(at - t).argmin())])) for t, _ in moments]
    stays = [stay for _, stay in moments]
    stays[-1] = 2600
    return frames, stays


def as_pictures(frames, look, box):
    x0, y0, x1, y1 = box
    out = []
    for frame in frames:
        part = frame[y0:y1, x0:x1]
        image = Image.fromarray(part, 'P')
        image.putpalette(sum(RECORDED[look], ()))
        image = image.convert('RGBA')
        image.putalpha(Image.fromarray(((part != 0) * 255).astype(np.uint8)))
        out.append(image)
    return out


def same_size(a, b):
    """Light and dark share one place in the README, so both pictures get the same size."""
    size = (max(a.width, b.width), max(a.height, b.height))
    out = []
    for image in (a, b):
        canvas = Image.new('RGBA', size)
        canvas.alpha_composite(image, ((size[0] - image.width) // 2, (size[1] - image.height) // 2))
        out.append(canvas)
    return out


def feet_alone(part, ink):
    """The feet touch the body. Their lower half is free, and the upper half has the same shape: use it as the stencil."""
    pixels = np.array(part)
    is_ink = (pixels[:, :, :3] == ink).all(-1) & (pixels[:, :, 3] > 0)
    height, width = is_ink.shape
    half = width // 2
    for y in range(height // 2):
        keep = np.zeros(width, bool)
        for side in (slice(0, half), slice(half, width)):
            xs = np.where(is_ink[height - 1 - y, side])[0] + side.start
            keep[xs.min():xs.max() + 1] = True
        between = np.zeros(width, bool)
        between[width // 4:width - width // 4] = True
        keep |= between & is_ink[y]        # the small bar that joins the feet
        pixels[y, ~keep] = 0
    return Image.fromarray(pixels)


# --- drawn pictures: title, buttons, labels, the line of gum
logo = Image.open(ROOT + '/assets/icons/128x128/io.github.pomogum.Pomogum.png').convert('RGBA')
logo = logo.crop(logo.getbbox())
for look, c in LOOKS.items():
    word = text('Pomogum', c['word'], SILKSCREEN, 8)
    title = Image.new('RGBA', (logo.width + 28 + word.width, max(logo.height, word.height)))
    title.alpha_composite(logo, (0, (title.height - logo.height) // 2))
    title.alpha_composite(word, (logo.width + 28, (title.height - word.height) // 2 + 4))
    save(title, f'title-{look}')
    for name, words, pink in [('install', 'Install', True), ('what', 'What it does', False), ('use', 'How to use', False),
                              ('log', 'The log', False), ('credits', 'Credits', False), ('pop', 'Pop the gum', True)]:
        save(button(words, look, pink), f'button-{name}-{look}')
    for name, left, right in [('linux', 'made for', 'Linux'), ('qt', 'built with', 'Qt 6'),
                              ('offline', 'internet', 'not needed'), ('licence', 'licence', 'MIT')]:
        save(label(left, right, look), f'label-{name}-{look}')
    line = Image.new('RGBA', (132, 28))
    for i in range(3):
        line.alpha_composite(gum(look), (i * 52, 0))
    save(line, f'line-{look}')

# --- the bunny alone: the bubble shivers, pops, and the gum stays on its face
for look in LOOKS:
    def sprite(name):
        return bigger(Image.open(f'{WORK}/sprites/{look}_{name}.png').convert('RGBA'), 2)
    shiver = [sprite(f'last{i:02d}') for i in (0, 1, 2, 1)]
    pop = [sprite(f'pop{i:02d}') for i in range(11)]
    save_moving(shiver * 4 + pop, [80] * 16 + [60] * 10 + [2400], f'pop-{look}')

# --- the recorded app: the whole session, and its real buttons
recorded = {look: session(look) for look in LOOKS}
ys, xs = np.where((np.stack([f for frames, _ in recorded.values() for f in frames]) != 0).any(0))
left, top = xs.min() - 4, ys.min() - 4
box = (left - left % 4, top - top % 4, xs.max() + 5, ys.max() + 5)    # one box for light and dark
pictures = {}
for look, (frames, stays) in recorded.items():
    pictures[look] = as_pictures(frames, look, box)
    save_moving(pictures[look], stays, f'session-{look}')

# where each control is in the picture of the session: check these when the layout of the app changes
CONTROLS = {'start': (168, 384, 280, 426), 'clock': (160, 296, 290, 338), 'plus': (326, 342, 364, 380),
            'gear': (84, 342, 124, 380), 'quit': (326, 300, 364, 338), 'feet': (118, 436, 334, 490)}
for name, (left, top, right, bottom) in CONTROLS.items():
    pair = []
    for look in LOOKS:
        source = pictures[look][30 if name == 'clock' else 0]      # the clock while it runs, the rest before the start
        part = source.crop((left, top, right, bottom))
        ink = (np.asarray(part)[:, :, :3] == LOOKS[look]['ink']).all(-1) & (np.asarray(part)[:, :, 3] > 0)
        ys, xs = np.where(ink)
        around = 8 if name == 'clock' else 0
        part = part.crop((max(0, xs.min() - around), max(0, ys.min() - around),
                          min(part.width, xs.max() + 1 + around), min(part.height, ys.max() + 1 + around)))
        if name == 'feet':
            part = feet_alone(part, LOOKS[look]['ink'])
        pair.append(part)
    for look, part in zip(LOOKS, same_size(*pair)):
        save(part, f'control-{name}-{look}')

for file in sorted(os.listdir(OUT)):
    image = Image.open(f'{OUT}/{file}')
    print(f'{file:28} shown at {image.width // FINE:3} x {image.height // FINE:3}   {os.path.getsize(f"{OUT}/{file}") // 1024:4} KB')
