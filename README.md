# spook-eye

A Pepper's ghost floating eye. An animated eyeball plays on a small round display lying face up
under a 45° clear reflector, so the eye appears to hang in the air inside a dark box.

This is a port of Adafruit's [Pepper's Ghost Monster Eye](https://learn.adafruit.com/peppers-ghost-monster-eye)
project to a cheaper board, the ESP32-2424S012. It also runs on the larger ESP32-4848S040. It uses
the [Adafruit Monster Eyes](https://github.com/adafruit/Adafruit_Monster_Eyes) library, adapted to
read its assets from LittleFS, and the guide's reference sketch,
[peppersGhostQualia.ino](https://github.com/adafruit/Adafruit_Learning_System_Guides/tree/main/Qualia/Qualia_S3_Peppers_Ghost_Monster_Eye/peppersGhostQualia).

<p align="center">
  <img src="images/hazel.jpg" width="32%" alt="Hazel eye on the ESP32-2424S012">
  <img src="images/demon.jpg" width="32%" alt="Demon eye with vertical eyelids">
  <img src="images/snake.jpg" width="32%" alt="Snake eye with vertical eyelids">
</p>
<p align="center"><em>The three eyes on the bare board: hazel, demon and snake.</em></p>

## Credits

- The eye rendering comes from Phil Burgess (Phil B.) and his
  [M4_Eyes](https://github.com/adafruit/Adafruit_Learning_System_Guides/tree/main/M4_Eyes) for the
  MONSTER M4SK. The [Adafruit Monster Eyes](https://github.com/adafruit/Adafruit_Monster_Eyes)
  library is built on it.
- The Pepper's ghost project and the `peppersGhostQualia` sketch are by Liz Clark for Adafruit
  Industries.
- The hazel, demon and snake eye graphics come from Adafruit's
  [M4_Eyes eye artwork](https://github.com/adafruit/Adafruit_Learning_System_Guides/tree/main/M4_Eyes/eyes).
  The demon iris texture is credited in `eyes/demon.eye`.

The Adafruit code and assets are MIT licensed, and their license headers are kept. If you build
one, please support Adafruit by buying from [adafruit.com](https://www.adafruit.com).

## Hardware

- **ESP32-2424S012**: a 1.28" round 240x240 IPS module with an ESP32-C3 on the back. The C3 is a
  single-core RISC-V at 160 MHz with 400 KB SRAM, 4 MB flash, no PSRAM and no FPU. It has a GC9A01
  display on SPI, a CST816 capacitive touch controller and a USB-C port.
- Or an **ESP32-4848S040**: a 4" square 480x480 IPS module in an "86 box" wall-plate format with
  an ESP32-S3 (dual core at 240 MHz, 16 MB flash, 8 MB PSRAM). It has an ST7701 display on a
  parallel RGB bus, a GT911 capacitive touch controller and a USB-C port behind a CH340. Mine was
  sold under the AITRIP name.
- A USB-C cable, plus a 5 V USB supply or power bank for standalone use. Some power banks switch
  off when the current draw is low. I haven't measured this board's draw.
- A sheet of thin clear acrylic or PETG for the reflector, and a box to put it in (see below).

### ESP32-2424S012 pin map

| Function             | GPIO |
| :------------------- | :--: |
| Display SCLK         | 6    |
| Display MOSI         | 7    |
| Display CS           | 10   |
| Display DC           | 2    |
| Display backlight    | 3    |
| Display reset        | none |
| Touch SDA            | 4    |
| Touch SCL            | 5    |
| Touch reset          | 1    |
| Touch interrupt      | 0 (not used; the touch controller is polled) |
| BOOT button          | 9    |

I confirmed the display pins with a test pattern on this board. The touch controller answers at
I2C address 0x15 with chip ID 0xB6.

### ESP32-4848S040 pin map

| Function               | GPIO |
| :--------------------- | :--: |
| Panel init SPI CS      | 39   |
| Panel init SPI SCK     | 48   |
| Panel init SPI MOSI    | 47   |
| DE, VSYNC, HSYNC, PCLK | 18, 17, 16, 21 |
| Red R0 to R4           | 11, 12, 13, 14, 0 |
| Green G0 to G5         | 8, 20, 3, 46, 9, 10 |
| Blue B0 to B4          | 4, 5, 6, 7, 15 |
| Display backlight      | 38   |
| Touch SDA              | 19   |
| Touch SCL              | 45   |

The display pins, timings and ST7701 init table come from the `ESP32_4848S040_86BOX_GUITION` entry
in [Arduino_GFX](https://github.com/moononournation/Arduino_GFX). The touch controller answers at
I2C address 0x5D on this board. GPIO0, the usual BOOT button, is a display data line, so this
board has no button the sketch can read.

The image is rotated 90° from the panel's native orientation. `TFT_ROTATION` in `src/main.cpp`
sets this (0 to 3, in quarter turns).

## Controls

On the ESP32-2424S012:

- **Tap the screen** or **short-press BOOT**: show the next eye (hazel, demon, snake, then back to
  hazel).
- **Long-press BOOT** (0.8 s): turn the "roll" on or off. When it's on, the eye slides off the top
  of the screen every 5 seconds and rises back from the bottom. It starts off.

BOOT is one of the two recessed buttons on the board. I haven't confirmed what the other one does.

On the ESP32-4848S040, the screen does both jobs:

- **Tap the screen**: show the next eye. The switch happens when the finger lifts.
- **Hold a finger on the screen** (0.8 s): turn the roll on or off.

On both boards, `n` and `r` over serial at 115200 baud do the same as a short and a long press.

Switching eyes rebuilds the lookup tables, so the screen pauses for a moment. Measured switch
times on the ESP32-2424S012: hazel 2.3 s, snake 4.3 s, demon 5.9 s. On the ESP32-4848S040 all
three take 0.4 to 0.5 s.

## Building and uploading

This needs [PlatformIO](https://platformio.org) (the CLI or the VS Code extension). The platform
is pinned to pioarduino 55.03.37 (Arduino-ESP32 3.3.7), which PlatformIO downloads on the first
build.

`platformio.ini` has one environment per board: `esp32-2424s012` and `esp32-4848s040`. Pick one
with `-e`. Without `-e`, PlatformIO builds and uploads both.

Plug the board in over USB-C. `platformio.ini` sets the port to `COM9` for the ESP32-2424S012 and
`COM10` for the ESP32-4848S040. Change `upload_port` and `monitor_port` to match your machine, or
delete those two lines to let PlatformIO find the board itself.

```sh
pio run -e esp32-2424s012 -t upload      # build and flash the firmware
pio run -e esp32-2424s012 -t uploadfs    # build and flash the LittleFS image from data/
pio device monitor -e esp32-2424s012     # optional: watch the log and frame rate
```

The two uploads are independent. After changing eye graphics, only `uploadfs` is needed, and
after changing code only `upload`. Neither one erases the whole chip.

If an upload to the ESP32-2424S012 can't connect, unplug the board, hold BOOT while plugging it
back in, release BOOT, and try again.

The ESP32-4848S040 ships with a demo firmware that the first upload overwrites. To keep a copy,
read the flash out first with
`esptool --port COM10 --baud 460800 read-flash 0 0x1000000 factory.bin`. On my board the serial
link corrupted data at 921600 baud, so the environment uploads at 460800.

### Mirroring for the reflector

The reflection reverses the image left to right. To compensate on the ESP32-2424S012, set
`-D MIRROR_IMAGE=1` in `platformio.ini` and flash again. The ESP32-4848S040 build has no mirror
option. The stock eyes are close to symmetric, so this matters most for
custom artwork.

## Performance

These are the boards' own measurements. The ESP32-2424S012 renders a single eye at 240x240 over
SPI at 40 MHz. The ESP32-4848S040 renders the same 240x240 eye and doubles each pixel to fill the
480x480 panel.

| Eye   | ESP32-2424S012 | ESP32-4848S040 |
| :---- | :------------: | :------------: |
| hazel | 38.5 fps       | 16 fps         |
| snake | 38.5 fps       | 16 fps         |
| demon | 36 fps         | 16 fps         |

Free heap while an eye is running is about 95 to 104 KB on the ESP32-2424S012 and 56 to 86 KB
on the ESP32-4848S040, which loads the full-size textures and runs with the display rotated 90°.

The firmware prints the frame rate and free heap to serial every 2 seconds.

## Eye graphics

`eyes/` holds the full-size originals and the files I generated from them. `data/` holds copies
with the textures halved.

- The ESP32-2424S012's LittleFS partition (1.4 MB) is built from `data/`.
- The ESP32-4848S040 has the RAM for the full-size textures, so its partition (3.4 MB) is built
  straight from `eyes/`. Its environment sets `custom_data_dir = eyes`, which `tools/data_dir.py`
  applies, because PlatformIO's own `data_dir` setting is project-wide.

On the ESP32-4848S040 the library loads the hazel and snake irises at 508x127 and reduces the
600x100 demon iris to 512x100.

Each eye is a `.eye` config file (JSON with comments) plus BMP textures, in the same format as the
[M4_Eyes](https://github.com/adafruit/Adafruit_Learning_System_Guides/tree/main/M4_Eyes) configs.
Paths in a `.eye` file are relative to the root of the filesystem.

### Changes from the stock eyes

- **Textures halved on the ESP32-2424S012.** The C3 can't hold the stock 512x128 iris in RAM next to the lookup tables,
  so `tools/shrink_eye.py` scales the iris and sclera to half size with area averaging. At 1.28"
  the difference isn't visible. The library also caps the sclera at 4 KB on every chip and shrinks
  anything larger when it loads.
- **Vertical eyelids on demon and snake.** `tools/make_eyelids.py` generates a pointed vertical
  opening shaped like a cat's eye. Both eyes set `"tracking": false`. With tracking on (the library
  default), the upper lid follows the iris and rests partway closed, which cuts off the top of the
  opening.

### Adding or swapping an eye

1. Put the eye's folder and `.eye` file in `eyes/`.
2. For the ESP32-2424S012, copy it into `data/` with its textures halved:
   ```sh
   python tools/shrink_eye.py eyes/<name> eyes/<name>.eye data 0.5
   ```
   The script needs Pillow (`pip install pillow`).
3. Optionally, generate vertical eyelids, then point `upperEyelid` and `lowerEyelid` at them in
   the `.eye` file and add `"tracking": false`:
   ```sh
   python tools/make_eyelids.py eyes/<name> 80 118
   ```
   The arguments are the half-width and half-height of the opening in pixels on a 240-pixel eye.
   The script also writes `eyelids_preview.png`.
4. Add the `.eye` path to `eyeFiles[]` in `src/main.cpp`.
5. Run `pio run -e <environment> -t uploadfs`, and `pio run -e <environment> -t upload` if you
   changed the code.

If an eye won't load, the serial log says why. Watch for the library shrinking a texture or the
eye to make it fit. On the C3 that means the texture is too big and should be scaled down before
upload.

## The reflector

- Lay the display face up and mount a clear sheet above it at **45°**. The viewer looks at the
  sheet horizontally and sees the eye floating behind it.
- Use a **thin sheet, about 0.5 mm**. The front and back surfaces each reflect, and a thick sheet
  separates the two reflections into a visible double image.
- Paint or line the inside of the box **matte black** and keep it dark. The illusion depends on
  the eye being the brightest thing behind the glass. The display's black background shows
  nothing, so only the eye appears.
- Hide the display from the viewer's direct line of sight with the box edge or a baffle.
- Set `MIRROR_IMAGE=1` if the reversed reflection matters (see above).

## Project layout

```
platformio.ini            board, platform, build flags
src/main.cpp              the sketch: eye cycling, roll, touch, fps report
lib/Adafruit_Monster_Eyes local copy of the library, patched for LittleFS (see its PATCHES.md)
data/                     LittleFS contents uploaded to the board
eyes/                     full-size eye sources and generated eyelids
tools/                    texture and eyelid scripts, per-board data folder script
images/                   photos for this README
```

## Changes to the library

`lib/Adafruit_Monster_Eyes` is upstream
[adafruit/Adafruit_Monster_Eyes](https://github.com/adafruit/Adafruit_Monster_Eyes) at commit
`b929494` (version 2.3.0). These are the changes:

- It reads `.eye` and BMP files from LittleFS. The upstream library needs a CIRCUITPY USB drive,
  which neither board can present: the C3 has no native USB, and the ESP32-4848S040 wires its
  USB port to a CH340.
- It precomputes the slit-pupil circles in `calcMap()`. The output tables are bit-identical to
  upstream. On the C3, which has no FPU, this cut a demon-eye switch from 21 s to 5.9 s.

Details are in [lib/Adafruit_Monster_Eyes/PATCHES.md](lib/Adafruit_Monster_Eyes/PATCHES.md).

## License

MIT. See [LICENSE](LICENSE). The Adafruit library keeps its own MIT
[LICENSE](lib/Adafruit_Monster_Eyes/LICENSE), and `src/main.cpp` keeps the SPDX header of the
sketch it was ported from.
