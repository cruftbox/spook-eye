---
name: project-spook-eye-status
description: "spook-eye state as of 2026-10-11 - two boards supported, repo published, open items not to re-raise"
metadata:
  node_type: memory
  type: project
  originSessionId: 9a17efb2-1f6f-4113-8ade-2c945fe5873e
  modified: 2026-10-12T02:38:11.236Z
---

The repo is https://github.com/cruftbox/spook-eye, public since 2026-12-15 (MIT, branch main, commits go straight to main).

**ESP32-2424S012 (C3, 1.28" round):** as of 2026-10-08 the user said it is "working well".

**ESP32-4848S040 (S3, 4" 480x480, sold as AITRIP):** ported on 2026-10-11 and pushed as commit `2bbbe73`. It uses the library's existing `Eyes_RGB666` backend at scale 2 (240 eye doubled to 480), `TFT_ROTATION 1`, GT911 touch at 0x5D (tap = next eye, 0.8 s hold = toggle roll, because GPIO0 is a panel data line and there is no button), and full-size artwork flashed from `eyes/` via `custom_data_dir` and `tools/data_dir.py`. Measured about 16 fps, 56 to 86 KB free heap.

User decisions on the 4848S040 port (2026-10-11): keep the C3 build alongside it, touch-hold for the roll toggle is fine, skip mirroring on this board.

What I verified was serial-only. The user asked for the 90 degree rotation after the first flash, so they saw a picture, but they never said whether rotation 1 was the right direction, whether touch tap/hold works, or whether the image shifts sideways under load.

Open items, none of them requested:
- C3: the second recessed button's function is unconfirmed (the user said it "does nothing apparent"). Don't call it reset.
- C3: MIRROR_IMAGE stays 0 until the user builds the reflector and decides. The 4848S040 has no mirror option (would need a library change).
- Battery-pack power is untested, and the current draw hasn't been measured.
- C3 touch taps were never explicitly confirmed by the user, but there have been no complaints.
- 4848S040 renders at 240 and pixel-doubles. Rendering at a true 480 needs about 484 KB of tables in PSRAM, which the library's notes say is slow. Not attempted.

**Why:** these are facts about the hardware and the user's decisions that the code doesn't record.
**How to apply:** don't re-raise the open items as tasks unless the user asks. See [[reference-spook-eye-hardware-workflow]] and [[feedback-keep-readme-current]].
