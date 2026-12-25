#!/usr/bin/env python3
"""Turn game renders into the tvOS icon and top shelf art: make_icon.py CITY HERO_ON_BLACK HERO_ON_GREY GREY FONT.otf ASSETS_DIR
The renders come from the playtester's icon mode; the two backgrounds give a clean cut-out with soft edges."""
import json, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
city = Image.open(sys.argv[1]).convert("RGB"); black, grey, plain = [np.array(Image.open(f).convert("RGB")).astype(float) for f in sys.argv[2:5]]; font, out = sys.argv[5], sys.argv[6]
alpha = np.clip(1 - (grey - black).mean(2) / plain.mean(2).clip(1), 0, 1); alpha = np.clip((alpha - .04) / .92, 0, 1); rgb = np.clip(black / alpha[..., None].clip(.05), 0, 255)
cut = Image.fromarray(np.dstack([rgb, alpha * 255]).astype("uint8"), "RGBA"); cut = cut.crop(cut.getchannel("A").point(lambda v: 255 * (v > 20)).getbbox())
def cover(im, w, h, cx=.5, cy=.5):
    k = max(w / im.width, h / im.height); r = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS); x, y = round((r.width - w) * cx), round((r.height - h) * cy); return r.crop((x, y, x + w, y + h))
def figure(w, h, size, cx, cy):  # with a soft shadow behind, so he stands off the city
    k = h * size / cut.height; r = cut.resize((round(cut.width * k), round(h * size)), Image.LANCZOS); o = Image.new("RGBA", (w, h)); at = (round(w * cx - r.width / 2), round(h * cy - r.height / 2))
    s = Image.new("L", (w, h)); s.paste(r.getchannel("A"), at); s = s.filter(ImageFilter.GaussianBlur(h * .022)).point(lambda v: int(v * .55)); o.paste(Image.new("RGBA", (w, h), (18, 16, 22, 255)), (0, 0), s); o.alpha_composite(r, (max(at[0], 0), max(at[1], 0)), (max(-at[0], 0), max(-at[1], 0))); return o
def shade(im, top, bottom):  # quieter towards the edges that carry the figure
    a = np.array(im).astype(float); g = np.linspace(top, bottom, a.shape[0])[:, None, None]; return Image.fromarray((a * g).clip(0, 255).astype("uint8"))
def save(path, files, body):
    os.makedirs(path, exist_ok=True); [i.save(f"{path}/{n}") for n, i in files.items()]; json.dump({**body, "info": {"author": "xcode", "version": 1}}, open(f"{path}/Contents.json", "w"), indent=1)
root = f"{out}/App Icon & Top Shelf Image.brandassets"; save(out, {}, {})
def stack(name, w, h, scales):
    d = f"{root}/{name}.imagestack"; save(d, {}, {"layers": [{"filename": "Front.imagestacklayer"}, {"filename": "Back.imagestacklayer"}]})
    for layer in ("Front", "Back"):
        save(f"{d}/{layer}.imagestacklayer", {}, {}); files, imgs = {}, []
        for s in scales:
            W, H = w * s, h * s; files[f"{layer}{s}.png"] = figure(W, H, 1.50, .53, .76) if layer == "Front" else shade(cover(city, W, H, .5, .3), 1.0, .72); imgs.append({"idiom": "tv", "filename": f"{layer}{s}.png", "scale": f"{s}x"} if len(scales) > 1 else {"idiom": "tv", "filename": f"{layer}{s}.png"})
        save(f"{d}/{layer}.imagestacklayer/Content.imageset", files, {"images": imgs})
stack("App Icon", 400, 240, (1, 2)); stack("App Icon - App Store", 1280, 768, (1,))
def shelf(name, w, h):
    files, imgs = {}, []
    for s in (1, 2):
        W, H = w * s, h * s; b = np.array(cover(city, W, H, .5, .35)).astype(float); b *= (1 - .58 * np.clip(1.15 - np.linspace(0, 1.9, W), 0, 1))[None, :, None]; b = Image.fromarray(b.astype("uint8")).convert("RGBA"); b.alpha_composite(figure(W, H, 1.35, .76, .66)); d = ImageDraw.Draw(b); f = ImageFont.truetype(font, 190 * s); f.set_variation_by_name("Extra Bold")
        x, y = W * .085, H * .33; d.text((x, y), "Bug-Man", (242, 237, 222), f); e = d.textlength("Bug", f); d.text((x + e, y), "-", (242, 173, 66), f); d.rectangle((x, y + 246 * s, x + d.textlength("Bug-Man", f), y + 251 * s), (242, 173, 66)); r = ImageFont.truetype(font, 46 * s); r.set_variation_by_name("Regular"); d.text((x, y + 276 * s), "No one asked for a hero.", (242, 237, 222), r)
        files[f"shelf{s}.png"] = b.convert("RGB"); imgs.append({"idiom": "tv", "filename": f"shelf{s}.png", "scale": f"{s}x"})
    save(f"{root}/{name}.imageset", files, {"images": imgs})
shelf("Top Shelf Image", 1920, 720); shelf("Top Shelf Image Wide", 2320, 720)
save(root, {}, {"assets": [{"filename": "App Icon.imagestack", "idiom": "tv", "role": "primary-app-icon", "size": "400x240"}, {"filename": "App Icon - App Store.imagestack", "idiom": "tv", "role": "primary-app-icon", "size": "1280x768"}, {"filename": "Top Shelf Image.imageset", "idiom": "tv", "role": "top-shelf-image", "size": "1920x720"}, {"filename": "Top Shelf Image Wide.imageset", "idiom": "tv", "role": "top-shelf-image-wide", "size": "2320x720"}]})
