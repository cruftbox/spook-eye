---
name: reference-spook-eye-hardware-workflow
description: "How to build, flash and test the spook-eye board from this Windows machine"
metadata:
  node_type: memory
  type: reference
  originSessionId: 9a17efb2-1f6f-4113-8ade-2c945fe5873e
  modified: 2026-10-12T02:38:13.827Z
---

- **pio location:** pio isn't on the bash PATH. Use `~/.platformio/penv/Scripts/pio.exe`, and set `PYTHONIOENCODING=utf-8` for upload, because esptool's progress output otherwise raises a UnicodeEncodeError (the upload still succeeds).
- **Board port:** the board is on COM9. Opening the port from .NET SerialPort can reset the board (rst 0x15). Don't leave background serial captures running while the user is testing, because they hold the port and reset the board.
- **Two boards, two envs (since 2026-10-11):** `esp32-2424s012` (C3, COM9) and `esp32-4848s040` (AITRIP 4" 480x480 ESP32-S3 N16R8, CH340 on COM10). Always pass `-e <env>` to pio. The S3 board's CH340 corrupts data at 921600, so use 460800. Its factory firmware is backed up at `backup/esp32-4848s040-factory.bin` (gitignored).
- **Serial test:** the firmware accepts 'n' (next eye) and 'r' (toggle roll) over serial, which lets me test without touching the board. Eye switches take 2 to 6 s.
- **Bash heredocs:** in this session, Bash-tool heredocs containing apostrophes failed twice with "unexpected EOF while looking for matching `'`". Write scripts and commit messages to the scratchpad with the Write tool and run them from there (`git commit -F`).
- **Line endings:** the working copy is CRLF and the index is LF (autocrlf). The Edit tool can leave a file LF; that doesn't affect commits.
- **Git bash sed:** `sed -i` on CRLF files strips the CRs. Restore them with `sed -i 's/$/\r/'`, or use the Edit tool.
- **GitHub account:** cruftbox, gh CLI already authenticated.

Related: [[project-spook-eye-status]]
