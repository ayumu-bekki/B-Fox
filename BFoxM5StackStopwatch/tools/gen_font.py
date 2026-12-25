#!/usr/bin/env python3
"""画面用のアンチエイリアス付きフォントを main/font/ に生成する。

  python3 tools/gen_font.py FONT_DIR

FONT_DIR: BIZUDPGothic-Regular.ttf と BIZUDPGothic-Bold.ttf を置いたフォルダ
  (https://github.com/google/fonts/tree/main/ofl/bizudpgothic, SIL OFL 1.1)

- text<サイズ>.vlw: ASCII と、main/ui.cc の文字列に含まれる文字だけを収録する。
  ui.cc に新しい文字を足したら、このスクリプトを実行し直すこと。
- digits.bin: 数字 0-9。縮小表示用に4段階の大きさを持つ(ui.cc の kDigit* と対応)。
Pillow が必要。"""
import pathlib
import re
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "main" / "font"
TEXT_SIZES = (18, 20, 24, 28, 40)
DIGIT_WIDTH, DIGIT_HEIGHT, DIGIT_LEVELS = 112, 128, 4


def text_characters():
    source = (ROOT / "main" / "ui.cc").read_text(encoding="utf-8")
    literals = "".join(re.findall(r'"((?:[^"\\\n]|\\.)*)"', source))
    return sorted({chr(c) for c in range(0x20, 0x7F)} | {c for c in literals if ord(c) > 0x7E})


def write_vlw(font_path, size, characters):
    font = ImageFont.truetype(str(font_path), size)
    ascent, descent = font.getmetrics()
    headers, bitmaps = b"", b""
    for c in characters:
        left, top, right, bottom = font.getbbox(c, anchor="ls")
        width, height = max(0, right - left), max(0, bottom - top)
        if width and height:
            image = Image.new("L", (width, height))
            ImageDraw.Draw(image).text((-left, -top), c, fill=255, font=font, anchor="ls")
            bitmaps += image.tobytes()
        else:
            width = height = left = top = 0
        headers += struct.pack(">IIIIiiI", ord(c), height, width, round(font.getlength(c)), -top, left, 0)
    data = struct.pack(">IIIIII", len(characters), 11, size, 0, ascent, descent) + headers + bitmaps
    (OUT / f"text{size}.vlw").write_bytes(data)
    print(f"text{size}.vlw: {len(characters)} glyphs, {len(data)} bytes")


def write_digits(font_path):
    # 4倍で描いてから縮小し、数字の高さがセルいっぱいになるようにする
    big = DIGIT_HEIGHT * 4
    font = ImageFont.truetype(str(font_path), big)
    boxes = [font.getbbox(str(d), anchor="ls") for d in range(10)]
    top, bottom = min(b[1] for b in boxes), max(b[3] for b in boxes)
    scale = big / (bottom - top)
    font = ImageFont.truetype(str(font_path), int(big * scale) - 4)
    boxes = [font.getbbox(str(d), anchor="ls") for d in range(10)]
    top, bottom = min(b[1] for b in boxes), max(b[3] for b in boxes)
    cells = []
    for d, box in enumerate(boxes):  # 枠は左右の余白を含む
        image = Image.new("L", (DIGIT_WIDTH * 4, big))
        x = (image.width - (box[2] - box[0])) // 2 - box[0]
        ImageDraw.Draw(image).text((x, (big - (bottom - top)) // 2 - top), str(d),
                                   fill=255, font=font, anchor="ls")
        cells.append(image)
    data = b""
    for level in range(DIGIT_LEVELS):
        size = (DIGIT_WIDTH >> level, DIGIT_HEIGHT >> level)
        for image in cells:
            data += image.resize(size, Image.Resampling.BOX).tobytes()
    (OUT / "digits.bin").write_bytes(data)
    print(f"digits.bin: {len(data)} bytes")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    fonts = pathlib.Path(sys.argv[1])
    OUT.mkdir(parents=True, exist_ok=True)
    characters = text_characters()
    for size in TEXT_SIZES:
        write_vlw(fonts / "BIZUDPGothic-Regular.ttf", size, characters)
    write_digits(fonts / "BIZUDPGothic-Bold.ttf")


if __name__ == "__main__":
    main()
