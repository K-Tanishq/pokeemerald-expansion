import os
from PIL import Image
import colorsys

# ==========================================
# SET YOUR FOLDER PATHS HERE
# ==========================================
INPUT_DIR = r"input_sprites"          # <-- Put your input folder path here
OUTPUT_DIR = r"graphics/pokemon/torterra/ancestral"  # <-- Final sprites & .pal files save here
SHINY_HUE_SHIFT = 0.18  # Hue shift for shiny palette (0.0-1.0)

FILES = {
    "front": "front.png",
    "front_anim": "front_anim.png",
    "back": "back.png",
    "icon1": "icon1.png",
    "icon2": "icon2.png",
}
# ==========================================

os.makedirs(OUTPUT_DIR, exist_ok=True)
BG_HEX = (136, 245, 178)  # #88F5B2

def clean_and_resize(filename, target_size):
    full_path = os.path.join(INPUT_DIR, filename)
    img = Image.open(full_path).convert("RGBA")
    pixels = img.load()
    w, h = img.size

    for y in range(h):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            if g > 180 and r < 180 and abs(g - BG_HEX[1]) < 65:
                pixels[x, y] = (0, 0, 0, 0)

    bbox = img.getbbox()
    if bbox:
        img = img.crop(bbox)
        max_side = max(img.size) + 4
        square = Image.new("RGBA", (max_side, max_side), (0, 0, 0, 0))
        square.paste(img, ((max_side - img.width) // 2, (max_side - img.height) // 2))
        img = square

    return img.resize(target_size, Image.Resampling.NEAREST)

def make_shiny(img):
    shiny = img.copy()
    pixels = shiny.load()
    for y in range(shiny.height):
        for x in range(shiny.width):
            r, g, b, a = pixels[x, y]
            if a > 0:
                h, s, v = colorsys.rgb_to_hsv(r/255, g/255, b/255)
                if s > 0.35 and v > 0.25:
                    h = (h + SHINY_HUE_SHIFT) % 1.0
                    nr, ng, nb = colorsys.hsv_to_rgb(h, s, v)
                    pixels[x, y] = (int(nr*255), int(ng*255), int(nb*255), a)
    return shiny

def save_jasc_pal(pal_data, pal_filename):
    # Exports a 16-color JASC-PAL file compatible with pokeemerald/gbagfx & Usenti
    pal_path = os.path.join(OUTPUT_DIR, pal_filename)
    with open(pal_path, "w", newline="\r\n") as f:
        f.write("JASC-PAL\n")
        f.write("0100\n")
        f.write("16\n")
        for i in range(16):
            r = pal_data[i * 3]
            g = pal_data[i * 3 + 1]
            b = pal_data[i * 3 + 2]
            f.write(f"{r} {g} {b}\n")

def finalize_gba_sheet(sprites, out_filenames, sizes, pal_filename=None):
    total_w = sum(s[0] for s in sizes)
    max_h = max(s[1] for s in sizes)
    atlas = Image.new("RGBA", (total_w, max_h), (0, 0, 0, 0))
    x_offset = 0
    for sp, (w, h) in zip(sprites, sizes):
        atlas.paste(sp, (x_offset, 0))
        x_offset += w

    rgb_atlas = Image.new("RGB", atlas.size, (0, 0, 0))
    rgb_atlas.paste(atlas, mask=atlas.split()[3])
    quantized = rgb_atlas.quantize(colors=15, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    
    pal_data = list(BG_HEX) + quantized.getpalette()[:15 * 3]
    pal_data += [0] * (768 - len(pal_data))

    if pal_filename:
        save_jasc_pal(pal_data, pal_filename)

    x_offset = 0
    for sp, (w, h), out_name in zip(sprites, sizes, out_filenames):
        piece = quantized.crop((x_offset, 0, x_offset + w, h))
        mask = sp.split()[3]
        out = Image.new("P", (w, h), 0)
        out.putpalette(pal_data)
        
        p_in, p_out, m_in = piece.load(), out.load(), mask.load()
        for y in range(h):
            for x in range(w):
                p_out[x, y] = (p_in[x, y] + 1) if m_in[x, y] > 128 else 0
        out.save(os.path.join(OUTPUT_DIR, out_name))
        x_offset += w

# --- RUN PIPELINE ---
f1 = clean_and_resize(FILES["front"], (64, 64))
f2 = clean_and_resize(FILES["front_anim"], (64, 64))
bk = clean_and_resize(FILES["back"], (64, 64))

front_sheet = Image.new("RGBA", (64, 128), (0, 0, 0, 0))
front_sheet.paste(f1, (0, 0))
front_sheet.paste(f2, (0, 64))

# Export Normal PNGs + normal.pal
finalize_gba_sheet(
    [front_sheet, bk],
    ["anim_front.png", "back.png"],
    [(64, 128), (64, 64)],
    pal_filename="normal.pal"
)

# Export Shiny PNGs + shiny.pal
finalize_gba_sheet(
    [make_shiny(front_sheet), make_shiny(bk)],
    ["shiny_front.png", "shiny_back.png"],
    [(64, 128), (64, 64)],
    pal_filename="shiny.pal"
)

# Export Mini-Icons (32x64)
i1 = clean_and_resize(FILES["icon1"], (32, 32))
i2 = clean_and_resize(FILES["icon2"], (32, 32))
icon_sheet = Image.new("RGBA", (32, 64), (0, 0, 0, 0))
icon_sheet.paste(i1, (0, 0))
icon_sheet.paste(i2, (0, 32))
finalize_gba_sheet([icon_sheet], ["icon.png"], [(32, 64)])

print(f"Done! Saved all PNGs, normal.pal, and shiny.pal to: {OUTPUT_DIR}")