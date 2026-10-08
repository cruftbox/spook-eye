"""Generate upper/lower eyelid bitmaps with a vertical almond opening.

Eyelid format (from Eyes_Assets.cpp, after M4_Eyes): 1-bit BMPs, one per lid.
In each column the white pixels span the lid's travel: for the upper lid the
top white pixel is where the lid sits when the eye is open and the bottom one
where it sits when closed; the lower lid is the mirror of that. A column with
open == closed is always shut.

The opening is a vertical lens: two circular arcs meeting in points at the top
and bottom. The lids meet a little below centre when the eye blinks, so the
upper lid travels further than the lower, as on a real eye.

Usage: python tools/make_eyelids.py <out_dir> [half_width] [half_height]
  e.g. python tools/make_eyelids.py eyes/demon 80 118
Writes upper_vertical.bmp, lower_vertical.bmp and eyelids_preview.png.
"""

import math
import sys
from pathlib import Path

from PIL import Image

SIZE = 240        # Eye size in pixels; the library rescales to the eye size
BLINK_DROP = 0.3  # Where the lids meet, as a fraction of the half-opening below centre


def opening_half_height(dx, half_w, half_h):
    """Half-height of the lens opening at horizontal offset dx from centre."""
    if abs(dx) >= half_w:
        return 0.0
    # Arc centred on the horizontal axis, passing through (+-half_w, 0) and
    # (0, +-half_h).
    c = (half_h * half_h - half_w * half_w) / (2.0 * half_w)
    r = c + half_w
    return math.sqrt(max(0.0, r * r - (c + abs(dx)) ** 2))


def main():
    out_dir = Path(sys.argv[1])
    half_w = float(sys.argv[2]) if len(sys.argv) > 2 else 80.0
    half_h = float(sys.argv[3]) if len(sys.argv) > 3 else 118.0

    upper = Image.new("1", (SIZE, SIZE), 0)
    lower = Image.new("1", (SIZE, SIZE), 0)
    preview = Image.new("L", (SIZE, SIZE), 0)
    cx = cy = (SIZE - 1) / 2.0

    for x in range(SIZE):
        h = opening_half_height(x + 0.5 - SIZE / 2.0, half_w, half_h)
        top = round(cy - h)
        bottom = round(cy + h)
        meet = round(cy + BLINK_DROP * h)
        for y in range(top, meet + 1):
            upper.putpixel((x, y), 1)
        for y in range(meet, bottom + 1):
            lower.putpixel((x, y), 1)
        # Preview: opening white, blink line grey, lid black.
        if h > 0:
            for y in range(top, bottom + 1):
                preview.putpixel((x, y), 255)
            preview.putpixel((x, meet), 128)

    out_dir.mkdir(parents=True, exist_ok=True)
    upper.save(out_dir / "upper_vertical.bmp")
    lower.save(out_dir / "lower_vertical.bmp")
    preview.save(out_dir / "eyelids_preview.png")
    print(f"wrote {out_dir}/upper_vertical.bmp, lower_vertical.bmp, "
          f"eyelids_preview.png (half-width {half_w}, half-height {half_h})")


if __name__ == "__main__":
    main()
