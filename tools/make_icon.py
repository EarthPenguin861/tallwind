#!/usr/bin/env python3
"""Turn two game renders into the tvOS icon and top shelf art: make_icon.py CITY.ppm HERO.ppm FONT.otf ASSETS_DIR"""
import json, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
city, hero, font, out = Image.open(sys.argv[1]).convert("RGB"), Image.open(sys.argv[2]).convert("RGB"), sys.argv[3], sys.argv[4]
a = np.array(hero).max(2) > 9; seen = Image.fromarray((a * 255).astype("uint8")).filter(ImageFilter.MedianFilter(5))
im = seen.copy(); ImageDraw.floodfill(im, (0, 0), 128); mask = Image.fromarray(((np.array(im) != 128) * 255).astype("uint8"))  # keep dark parts inside the outline
edge = mask.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(1)); cut = Image.new("RGBA", hero.size, (24, 14, 40, 0)); cut.putalpha(edge); cut.paste(hero, (0, 0), mask); cut = cut.crop(edge.getbbox())
def cover(im, w, h, cx=.5, cy=.5):
    k = max(w / im.width, h / im.height); r = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS); x, y = round((r.width - w) * cx), round((r.height - h) * cy); return r.crop((x, y, x + w, y + h))
def figure(w, h, size, cx, cy):
    k = h * size / cut.height; r = cut.resize((round(cut.width * k), round(h * size)), Image.LANCZOS); o = Image.new("RGBA", (w, h)); o.paste(r, (round(w * cx - r.width / 2), round(h * cy - r.height / 2)), r); return o
def save(path, files, body):
    os.makedirs(path, exist_ok=True); [i.save(f"{path}/{n}") for n, i in files.items()]; json.dump({**body, "info": {"author": "xcode", "version": 1}}, open(f"{path}/Contents.json", "w"), indent=1)
root = f"{out}/App Icon & Top Shelf Image.brandassets"; save(out, {}, {})
def stack(name, w, h, scales):
    d = f"{root}/{name}.imagestack"; save(d, {}, {"layers": [{"filename": "Front.imagestacklayer"}, {"filename": "Back.imagestacklayer"}]})
    for layer in ("Front", "Back"):
        save(f"{d}/{layer}.imagestacklayer", {}, {}); files, imgs = {}, []
        for s in scales:
            W, H = w * s, h * s; files[f"{layer}{s}.png"] = figure(W, H, .98, .52, .53) if layer == "Front" else cover(city, W, H, .5, .4); imgs.append({"idiom": "tv", "filename": f"{layer}{s}.png", "scale": f"{s}x"} if len(scales) > 1 else {"idiom": "tv", "filename": f"{layer}{s}.png"})
        save(f"{d}/{layer}.imagestacklayer/Content.imageset", files, {"images": imgs})
stack("App Icon", 400, 240, (1, 2)); stack("App Icon - App Store", 1280, 768, (1,))
def shelf(name, w, h):
    files, imgs = {}, []
    for s in (1, 2):
        W, H = w * s, h * s; b = cover(city, W, H, .5, .35).convert("RGBA"); b.alpha_composite(figure(W, H, 1.05, .74, .54)); d = ImageDraw.Draw(b); f = ImageFont.truetype(font, 170 * s); f.set_variation_by_name("Extra Bold"); d.text((W * .09, H * .36), "Tallwind", (255, 247, 225), f, stroke_width=9 * s, stroke_fill=(24, 14, 40)); files[f"shelf{s}.png"] = b.convert("RGB"); imgs.append({"idiom": "tv", "filename": f"shelf{s}.png", "scale": f"{s}x"})
    save(f"{root}/{name}.imageset", files, {"images": imgs})
shelf("Top Shelf Image", 1920, 720); shelf("Top Shelf Image Wide", 2320, 720)
save(root, {}, {"assets": [{"filename": "App Icon.imagestack", "idiom": "tv", "role": "primary-app-icon", "size": "400x240"}, {"filename": "App Icon - App Store.imagestack", "idiom": "tv", "role": "primary-app-icon", "size": "1280x768"}, {"filename": "Top Shelf Image.imageset", "idiom": "tv", "role": "top-shelf-image", "size": "1920x720"}, {"filename": "Top Shelf Image Wide.imageset", "idiom": "tv", "role": "top-shelf-image-wide", "size": "2320x720"}]})
