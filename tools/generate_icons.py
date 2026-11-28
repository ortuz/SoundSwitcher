"""Generate the Sound Switcher application/tray icon.

Run with a Python environment that has Pillow installed:
    python tools/generate_icons.py
"""

from __future__ import annotations

import math
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "icons"
OUT.mkdir(parents=True, exist_ok=True)

SIZE = 1024
SS = 2  # supersampling for smooth edges
W = SIZE * SS


def lerp(a: int, b: int, t: float) -> int:
    return round(a + (b - a) * t)


def gradient_image(size: int, top_left: tuple[int, int, int], bottom_right: tuple[int, int, int]) -> Image.Image:
    img = Image.new("RGBA", (size, size))
    px = img.load()
    for y in range(size):
        for x in range(size):
            t = (x + y) / (2 * (size - 1))
            px[x, y] = (
                lerp(top_left[0], bottom_right[0], t),
                lerp(top_left[1], bottom_right[1], t),
                lerp(top_left[2], bottom_right[2], t),
                255,
            )
    return img


def rounded_mask(size: int, radius: int, inset: int) -> Image.Image:
    mask = Image.new("L", (size, size), 0)
    d = ImageDraw.Draw(mask)
    d.rounded_rectangle((inset, inset, size - 1 - inset, size - 1 - inset), radius=radius, fill=255)
    return mask


def build_base() -> Image.Image:
    canvas = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    inset = 42 * SS
    radius = 232 * SS

    # Main mint gradient.
    bg = gradient_image(W, (66, 235, 173), (14, 173, 132))

    # A soft radial highlight gives the tile some depth without looking glossy.
    highlight = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    hpx = highlight.load()
    cx, cy, r = 280 * SS, 240 * SS, 660 * SS
    for y in range(W):
        for x in range(W):
            dist = math.hypot(x - cx, y - cy)
            if dist < r:
                alpha = int(52 * (1 - dist / r) ** 2)
                hpx[x, y] = (230, 255, 241, alpha)
    bg = Image.alpha_composite(bg, highlight)

    tile = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    tile.paste(bg, (0, 0), rounded_mask(W, radius, inset))

    # Thin inner rim.
    rim = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    rd = ImageDraw.Draw(rim)
    rd.rounded_rectangle(
        (inset + 3 * SS, inset + 3 * SS, W - inset - 3 * SS, W - inset - 3 * SS),
        radius=radius - 4 * SS,
        outline=(217, 255, 238, 130),
        width=3 * SS,
    )
    tile = Image.alpha_composite(tile, rim)

    # Speaker body + cone.
    dark = (5, 27, 22, 255)
    body = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    bd = ImageDraw.Draw(body)
    bd.rounded_rectangle(
        (232 * SS, 394 * SS, 442 * SS, 630 * SS),
        radius=38 * SS,
        fill=dark,
    )
    bd.polygon(
        [
            (410 * SS, 444 * SS),
            (574 * SS, 300 * SS),
            (624 * SS, 338 * SS),
            (624 * SS, 686 * SS),
            (574 * SS, 724 * SS),
            (410 * SS, 580 * SS),
        ],
        fill=dark,
    )
    bd.rounded_rectangle((566 * SS, 315 * SS, 644 * SS, 709 * SS), radius=32 * SS, fill=dark)

    # Sound waves. Rounded caps are drawn manually.
    for radius_wave, width_wave in ((116, 40), (198, 36), (280, 31)):
        box = (
            (614 - radius_wave) * SS,
            (512 - radius_wave) * SS,
            (614 + radius_wave) * SS,
            (512 + radius_wave) * SS,
        )
        bd.arc(box, start=-50, end=50, fill=dark, width=width_wave * SS)
        for angle in (-50, 50):
            a = math.radians(angle)
            ex = (614 + radius_wave * math.cos(a)) * SS
            ey = (512 + radius_wave * math.sin(a)) * SS
            rad = (width_wave * SS) / 2
            bd.ellipse((ex - rad, ey - rad, ex + rad, ey + rad), fill=dark)

    tile = Image.alpha_composite(tile, body)
    return tile


def main() -> None:
    tile = build_base().resize((SIZE, SIZE), Image.Resampling.LANCZOS)

    png256 = tile.resize((256, 256), Image.Resampling.LANCZOS)
    png256.save(OUT / "app.png", optimize=True)
    tile.resize((512, 512), Image.Resampling.LANCZOS).save(OUT / "app-512.png", optimize=True)

    sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
    frames = [tile.resize((s, s), Image.Resampling.LANCZOS) for s in sizes]
    frames[0].save(
        OUT / "app.ico",
        format="ICO",
        sizes=[(s, s) for s in sizes],
        append_images=frames[1:],
    )
    print(f"Wrote {OUT / 'app.ico'}, {OUT / 'app.png'}, {OUT / 'app-512.png'}")


if __name__ == "__main__":
    main()
