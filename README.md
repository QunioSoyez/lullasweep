# LullaSweep

A pink Warzone-style heartbeat-sensor desk toy for Lulla, running on a 2.8" CYD
(ESP32-2432S028R, ILI9341). A pink radar sweep circles her photo, heart "contacts"
blink in, and tapping the screen drops a loadout crate with a positive-vibes message.

> Work in progress. Full setup and usage notes are added at the end of the build.

## Build and flash (Windows, PowerShell)

`pio` isn't on PATH, so use its full path. Run these from the `lullasweep` folder.
Close any serial monitor before uploading.

```powershell
# Build and upload to the board
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e cyd -t upload
# Watch serial output (Ctrl+C to quit)
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device monitor -b 115200
```

## Regenerating the art

The photo, radar background and angle table are generated into `src/assets/` from
`assets_src/lulla.jpg`. After changing the photo or the tint settings at the top of
`tools/make_assets.py`:

```powershell
# One-time: install Pillow
pip install pillow
# Rebuild src/assets/*.h and the preview PNGs in assets_src/
python tools/make_assets.py
```

## Layout

- `lib/core/` - pure logic (sweep math, etc.), unit-tested on a PC
- `src/` - board code (display, scenes, touch, Wi-Fi)
- `src/assets/` - generated art headers (don't edit by hand)
- `tools/make_assets.py` - art generator
- `test/test_core/` - unit tests
