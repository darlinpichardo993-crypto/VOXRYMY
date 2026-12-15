#!/usr/bin/env python3
"""Generates the VOXYMY brand assets (original artwork, same geometry as Source/GUI/LogoMark.cpp).

Outputs: logo.svg, logo.png, icon.ico, installer_wizard.bmp, installer_small.bmp
Usage:   python generate_branding.py        (requires Pillow)
"""
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).parent
NAVY_900, NAVY_800, NAVY_950 = (7, 13, 28), (11, 20, 48), (4, 7, 15)
ACCENT, SILVER_HI, SILVER_LO = (45, 180, 255), (241, 244, 250), (125, 135, 155)


def wave_points(steps=48):
    pts = []
    for i in range(steps + 1):
        t = i / steps
        pts.append((0.04 + 0.92 * t, 0.50 - 0.16 * math.sin(t * 2 * math.pi * 2)))
    return pts


def draw_mark(size, background=None):
    """Returns an RGBA image with the mark, supersampled 4x for smooth edges."""
    s = size * 4
    img = Image.new("RGBA", (s, s), background or (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    P = lambda x, y: (x * s, y * s)
    stroke = int(0.13 * s)
    v = [P(0.10, 0.14), P(0.50, 0.86), P(0.90, 0.14)]
    # silver vertical gradient for the V
    layer = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(layer).line(v, fill=(255, 255, 255, 255), width=stroke, joint="curve")
    grad = Image.new("RGBA", (s, s))
    gd = ImageDraw.Draw(grad)
    for y in range(s):
        t = min(1, max(0, (y / s - 0.1) / 0.8))
        c = tuple(int(SILVER_HI[k] * (1 - t) + SILVER_LO[k] * t) for k in range(3)) + (255,)
        gd.line([(0, y), (s, y)], fill=c)
    img.paste(grad, (0, 0), layer.split()[3])
    d = ImageDraw.Draw(img)
    d.line([P(*p) for p in wave_points()], fill=ACCENT + (255,), width=int(0.045 * s), joint="curve")
    return img.resize((size, size), Image.LANCZOS)


def write_svg():
    wave = " ".join(("M" if i == 0 else "L") + f"{x * 100:.2f} {y * 100:.2f}" for i, (x, y) in enumerate(wave_points()))
    svg = f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100" width="512" height="512">
  <title>VOXYMY</title>
  <defs>
    <linearGradient id="silver" x1="0" y1="0.1" x2="0" y2="0.9">
      <stop offset="0" stop-color="#f1f4fa"/><stop offset="1" stop-color="#7d879b"/>
    </linearGradient>
  </defs>
  <path d="M10 14 L50 86 L90 14" fill="none" stroke="url(#silver)" stroke-width="13" stroke-linejoin="miter"/>
  <path d="{wave}" fill="none" stroke="#2db4ff" stroke-width="4.5" stroke-linecap="round" stroke-linejoin="round"/>
</svg>
"""
    (OUT / "logo.svg").write_text(svg)


def font(size, bold=True):
    for name in ("DejaVuSans-Bold.ttf", "arialbd.ttf", "Arial Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default()


def main():
    write_svg()
    logo = draw_mark(1024)
    logo.save(OUT / "logo.png")

    icon_bg = Image.new("RGBA", (256, 256), NAVY_900 + (255,))
    mark = draw_mark(208)
    icon_bg.paste(mark, (24, 24), mark)
    icon_bg.save(OUT / "icon.ico", sizes=[(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)])

    # Inno Setup wizard images (BMP): 164x314 and 55x58
    wiz = Image.new("RGB", (164, 314), NAVY_900)
    wd = ImageDraw.Draw(wiz)
    for y in range(314):
        t = y / 313
        wd.line([(0, y), (164, y)], fill=tuple(int(NAVY_800[k] * (1 - t) + NAVY_950[k] * t) for k in range(3)))
    m = draw_mark(120)
    wiz.paste(m, (22, 60), m)
    wd.text((82, 215), "VOXYMY", font=font(22), fill=SILVER_HI, anchor="mm")
    wd.text((82, 240), "YMY AUDIO ENGINEERING", font=font(8), fill=ACCENT, anchor="mm")
    wiz.save(OUT / "installer_wizard.bmp")

    small = Image.new("RGB", (55, 58), NAVY_900)
    ms = draw_mark(46)
    small.paste(ms, (4, 6), ms)
    small.save(OUT / "installer_small.bmp")
    print("Brand assets written to", OUT)


if __name__ == "__main__":
    main()
