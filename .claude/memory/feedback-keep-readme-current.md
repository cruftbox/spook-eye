---
name: feedback-keep-readme-current
description: spook-eye - update README.md alongside code changes before committing
metadata:
  node_type: memory
  type: feedback
  originSessionId: 9a17efb2-1f6f-4113-8ade-2c945fe5873e
  modified: 2026-10-12T02:36:09.754Z
---

On 2026-10-11, when asking for a commit and push of the ESP32-4848S040 port, the user said "Keep the readme up to date."

**Why:** the README is the project's public documentation (pin maps, controls, measured performance, build steps) and the repo is published on GitHub.
**How to apply:** when a change in spook-eye alters behaviour, hardware support, build steps or measured numbers, update README.md in the same commit. My interpretation: this is a standing expectation for this repo, not only that one commit. Commits have gone directly to `main` (solo repo). See [[project-spook-eye-status]].
