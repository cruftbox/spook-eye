"""Copy an eye folder into data/, halving the iris and sclera textures.

The ESP32-C3 cannot hold the stock 512x128 iris textures in RAM alongside the
eye's lookup tables, so textures are downscaled ahead of time with box
(area-average) filtering. Eyelid bitmaps are copied unchanged: the library
reduces them to 960 bytes of tables regardless of their size.

Usage: python tools/shrink_eye.py <eye_dir> <config.eye> [data_dir] [scale]
  e.g. python tools/shrink_eye.py eyes/hazel eyes/hazel.eye data 0.5
"""

import json
import re
import shutil
import sys
from pathlib import Path

from PIL import Image


def texture_paths(config_text):
    # .eye files are JSON with // comments; strip them before parsing.
    cfg = json.loads(re.sub(r"//[^\n]*", "", config_text))
    return {cfg[k] for k in ("irisTexture", "scleraTexture") if k in cfg}


def main():
    eye_dir = Path(sys.argv[1])
    config = Path(sys.argv[2])
    data_dir = Path(sys.argv[3]) if len(sys.argv) > 3 else Path("data")
    scale = float(sys.argv[4]) if len(sys.argv) > 4 else 0.5

    out_dir = data_dir / eye_dir.name
    out_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy(config, data_dir / config.name)
    textures = {Path(p).name for p in texture_paths(config.read_text())}

    for bmp in sorted(eye_dir.glob("*.bmp")):
        dst = out_dir / bmp.name
        if bmp.name not in textures:
            shutil.copy(bmp, dst)
            print(f"{bmp} -> {dst} (copied)")
            continue
        img = Image.open(bmp).convert("RGB")
        w = max(1, round(img.width * scale))
        h = max(1, round(img.height * scale))
        img.resize((w, h), Image.Resampling.BOX).save(dst, "BMP")
        print(f"{bmp} {img.width}x{img.height} -> {dst} {w}x{h}")


if __name__ == "__main__":
    main()
