# Local changes

This is a copy of [adafruit/Adafruit_Monster_Eyes](https://github.com/adafruit/Adafruit_Monster_Eyes)
at commit `b9294941badd2f7a59bdf976668d9586c46bd872` (version 2.3.0), MIT licensed,
changed for the ESP32-C3, which has no native USB and so cannot present a CIRCUITPY drive. The
ESP32-4848S040 (ESP32-S3 behind a CH340) uses the same LittleFS path, with the library's own
`Eyes_RGB666` backend unchanged.

All changes are behind `MONSTER_EYES_LITTLEFS`. Without that define the library builds as upstream.

- `src/Adafruit_Monster_Eyes.h`: skip the Adafruit_SPIFlash, Adafruit_TinyUSB and SdFat includes.
- `src/Eyes_Assets.cpp`: read `.eye` and BMP files from LittleFS through a small shim that keeps
  the upstream `File32` / `fatfs.open()` names. Paths without a leading `/` are treated as rooted.
  USB drive mode is compiled out; `runDriveMode()` logs an error and returns.
- `library.json` (new): lists only the dependencies this build uses, so PlatformIO does not pull in
  TinyUSB, SdFat, PicoDVI and the rest from `library.properties`.
- `src/Adafruit_Monster_Eyes.cpp` `calcMap()` (not behind the define): the slit-pupil pass
  computes its 127 pupil circles once instead of once per pixel. The tables are bit-identical
  (checked by checksum on all three eyes); on the ESP32-C3, which has no FPU, a demon-eye switch
  dropped from 21.3 s to 5.9 s and snake from 12.5 s to 4.3 s.
- Removed the PicoDVI, Qualia and two-eye examples, which do not apply to this board.
