# Blaze Sundial

A calm, data-driven **UNA Watch** clockface (`APP_TYPE "Clockface"`, App ID `496A28ADB1C8A978`).

Works standalone out of the box with a clean alpine sundial default, four clock styles (`sundial`, `minimal`, `trail`, `analog`), dark/daylight themes, guarded heart-rate subscription (only powers on HR when a slot uses it), and an optional **classic hourly cuckoo chime** easter egg.

Pairs seamlessly with the open-source **Blaze** desktop app (**Watch -> Blaze Sundial**) via `/Apps/SharedData/face.json`.

## Build & Test

```bash
UNA_SDK=/path/to/una-sdk ./scripts/build_simulators.sh --tests
UNA_SDK=/path/to/una-sdk ./scripts/capture_screenshots.py
UNA_SDK=/path/to/una-sdk ./scripts/prepare_submission.sh --version 0.1.0
```
