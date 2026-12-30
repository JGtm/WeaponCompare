"""Draws icon.png (256x256). Needs Pillow. banner.png is the poster, docs/poster.jpg."""
from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).parent
S = 3  # drawn larger, then reduced
BACK, CARD, EDGE, WHITE, TRACK = "#1c1838", "#322b5c", "#0f0c20", "#ffffff", "#4a427c"
BETTER, WORSE = "#35b6d6", "#d3202f"  # as on the game's card


def canvas(w, h):
    im = Image.new("RGB", (w * S, h * S), BACK)
    return im, ImageDraw.Draw(im)


def save(im, path):
    im.resize((im.width // S, im.height // S), Image.LANCZOS).save(path, optimize=True)


def box(d, x0, y0, x1, y1, fill, r=0):
    d.rounded_rectangle([v * S for v in (x0, y0, x1, y1)], r * S, fill=fill)


def arrow(d, x, y, h, up, fill):
    k = -1 if up else 1
    d.polygon([(a * S, b * S) for a, b in ((x - h * 0.45, y), (x + h * 0.45, y), (x, y + k * h * 0.55))], fill=fill)
    box(d, x - h * 0.14, min(y, y - k * h * 0.5), x + h * 0.14, max(y, y - k * h * 0.5), fill)


def bar(d, x, y, w, h, now, other):
    """A rating: this weapon's, and how far the other one's is."""
    box(d, x, y, x + w, y + h, TRACK)
    box(d, x, y, x + w * min(now, other), y + h, WHITE)
    box(d, x + w * min(now, other), y, x + w * max(now, other), y + h, BETTER if now > other else WORSE)


def icon():
    im, d = canvas(256, 256)
    box(d, 24, 24, 232, 232, CARD, 34)
    arrow(d, 88, 92, 74, True, BETTER)
    arrow(d, 168, 92, 74, False, WORSE)
    bar(d, 52, 152, 152, 20, 0.85, 0.5)
    bar(d, 52, 186, 152, 20, 0.45, 0.75)
    save(im, OUT / "icon.png")


icon()
