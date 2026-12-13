#!/usr/bin/env python3
"""Build the icon, the banner image, the banner sound and the QR code.

Run: python3 tools/gen_gfx.py
Needs: pillow, qrcode
"""
import glob
import math
import os
import struct
import wave

from PIL import Image, ImageDraw, ImageFont
import qrcode

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)

RED = (248, 81, 73, 255)
DARK = (13, 17, 23, 255)
FG = (230, 237, 243, 255)
MUT = (139, 148, 158, 255)
CARD = (22, 27, 34, 255)


def font(size):
    try:
        return ImageFont.load_default(size=size)
    except TypeError:
        return ImageFont.load_default()


def draw_icon(path):
    s = 4
    im = Image.new("RGBA", (48 * s, 48 * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, 48 * s - 1, 48 * s - 1], radius=10 * s, fill=(150, 24, 30, 255))
    d.rounded_rectangle([s, s, 47 * s, 47 * s], radius=9 * s, fill=(190, 30, 38, 255))
    d.rectangle([14 * s, 11 * s, 34 * s, 15 * s], fill=(255, 255, 255, 255))
    d.rectangle([20 * s, 7 * s, 28 * s, 11 * s], fill=(255, 255, 255, 255))
    d.polygon([(15 * s, 16 * s), (33 * s, 16 * s), (31 * s, 41 * s), (17 * s, 41 * s)],
              fill=(255, 255, 255, 255))
    for x in (21, 24, 27):
        d.rectangle([x * s, 21 * s, (x + 1) * s - 1, 36 * s], fill=(190, 30, 38, 255))
    im.resize((48, 48), Image.LANCZOS).save(path)


def draw_banner(path):
    im = Image.new("RGBA", (256, 128), DARK)
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 255, 3], fill=RED)
    d.rectangle([0, 125, 255, 127], fill=RED)

    # warning triangle
    pts = [(40, 22), (76, 94), (4, 94)]
    d.polygon(pts, fill=RED)
    d.rectangle([37, 46, 43, 70], fill=DARK)
    d.rectangle([37, 77, 43, 84], fill=DARK)

    title = "3DS FILE ERASER"
    size = 22
    while size > 10 and d.textlength(title, font=font(size)) > 158:
        size -= 1
    d.text((88, 26), title, font=font(size), fill=FG)
    d.text((88, 54), "Delete files on your SD card", font=font(11), fill=MUT)
    d.text((88, 70), "Not the system memory.", font=font(11), fill=MUT)
    d.text((88, 94), "Do not delete important files.", font=font(11), fill=RED)
    im.convert("RGB").save(path)


def write_wav(path):
    rate = 44100
    frames = []

    def tone(freq, dur, vol=0.32):
        n = int(rate * dur)
        for i in range(n):
            t = i / rate
            env = math.exp(-4.0 * t / dur)
            frames.append(int(32767 * vol * env * math.sin(2 * math.pi * freq * t)))

    def silence(dur):
        frames.extend([0] * int(rate * dur))

    tone(784.0, 0.16)
    silence(0.04)
    tone(1046.5, 0.24)
    silence(0.10)

    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(b"".join(struct.pack("<h", max(-32768, min(32767, f))) for f in frames))


def write_qr(path, url):
    qr = qrcode.QRCode(box_size=8, border=4, error_correction=qrcode.constants.ERROR_CORRECT_M)
    qr.add_data(url)
    qr.make(fit=True)
    img = qr.make_image(fill_color="#0d1117", back_color="white")
    img.save(path)


def compose_shots(shot_dir, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    for name in ("warning", "browse", "confirm"):
        top_path = glob.glob(os.path.join(shot_dir, f"*-{name}-top.png"))[0]
        bot_path = glob.glob(os.path.join(shot_dir, f"*-{name}-bottom.png"))[0]
        top = Image.open(top_path).convert("RGB")
        bot = Image.open(bot_path).convert("RGB")
        canvas = Image.new("RGB", (top.width + bot.width + 12, top.height), (13, 17, 23))
        canvas.paste(top, (0, 0))
        canvas.paste(bot, (top.width + 12, 0))
        canvas.save(os.path.join(out_dir, f"{name}.png"))


def main():
    gfx = os.path.join(REPO, "gfx")
    docs = os.path.join(REPO, "docs")
    os.makedirs(gfx, exist_ok=True)
    os.makedirs(docs, exist_ok=True)

    draw_icon(os.path.join(gfx, "icon48.png"))
    draw_banner(os.path.join(gfx, "banner256.png"))
    write_wav(os.path.join(gfx, "banner.wav"))
    write_qr(os.path.join(docs, "qr-cia.png"),
             "https://github.com/wgsgmilo-bit/3ds-file-eraser/releases/latest/download/FileEraser3DS.cia")

    shots = os.environ.get("SHOT_DIR")
    if shots:
        compose_shots(shots, os.path.join(docs, "shots"))
    print("gfx written")


if __name__ == "__main__":
    main()
