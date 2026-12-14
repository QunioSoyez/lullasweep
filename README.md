# LullaSweep

A pink Warzone-style heartbeat-sensor desk toy for Lulla, running on a 2.8" CYD
(ESP32-2432S028R family, ILI9341). Her pink-tinted photo shows at power-on, then a pink
radar sweep circles a beating heart while mint heart "contacts" blink in. Tap the screen
for a Loadout Drop: a gold crate falls in, pops open, and shows a positive-vibes message
with her photo.

## Using it

- **Power:** any USB-C phone charger or a PC port.
- **Tap the screen:** drops a loadout crate with a random message. Tap the message card to
  close it early, or it goes back to the radar on its own after 6 seconds. Messages don't
  repeat until every one has been shown.
- **Clock:** bottom-right corner, 12-hour, Eastern time. It appears once the board is on
  Wi-Fi and has the time.
- **Night mode:** from 10 PM to 7 AM the screen and the LED fade down so it isn't glaring
  in a dark room.

### First-time Wi-Fi setup (or a new router)

The radar keeps running the whole time; Wi-Fi is only needed for the clock.

1. Power the board on.
2. On a phone, open Wi-Fi settings and join the network **LullaSweep-Setup**.
3. A setup page should pop up. If it doesn't, open a browser and go to `192.168.4.1`.
4. Tap **Configure WiFi**, pick the home network, type its password, and save.
5. The phone drops off LullaSweep-Setup, and the clock appears within about a minute.

The board remembers the network. If the router is down or replaced, the board opens
LullaSweep-Setup again after about 20 seconds (repeat the steps above for a new router)
and keeps retrying the saved network every minute, so it reconnects on its own when the
old router comes back.

## Build and flash (Windows, PowerShell)

`pio` isn't on PATH, so use its full path. Run these from the `lullasweep` folder.
Close any serial monitor before uploading.

Pick the build environment for the board:

- `cyd2usb` - **Lulla's board** (ESP32-2432S028 with both micro-USB and USB-C). Same as
  `cyd` plus colour inversion and crisper photos for its panel. Flash it over the
  micro-USB port (USB-C only works with a USB-A-to-C cable on these boards).
- `cyd` - the single USB-C "ESP32-32E" board LullaSweep was developed on.

```powershell
# Build and upload to Lulla's board
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e cyd2usb -t upload
# Watch serial output (Ctrl+C to quit)
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device monitor -b 115200
```

Serial prints one status line a second: FPS, draw/frame time, free heap and backlight
level (`bl:`), plus Wi-Fi events and which message each loadout drop picked.

## Editing the messages

Messages live in `lib/core/messages.cpp`. Add, remove or reorder freely, then build and
flash. Rules:

- Plain ASCII only: no emoji and no curly quotes or apostrophes (the card font can't draw
  them; use `'` not `’`).
- Short: each must fit in 4 lines of 22 characters on the card.
- Keep at least 30 so the shuffle stays fresh.

The unit tests (`test_messages_fit`) check all three rules.

## Changing the look

| What | Where |
|---|---|
| Night dim level and hours | `BL_NIGHT`, `BL_NIGHT_START_MIN`, `BL_NIGHT_END_MIN` in `lib/core/backlight.h` |
| LED pink mix | `lib/core/led_color.cpp` (blue = 35% of red) |
| Radar colors (sweep, heart, blips, clock) | top of `src/radar_scene.cpp` |
| Loadout colors (smoke, crate, card) | top of `src/loadout_scene.cpp` |
| Loadout timings | `lib/core/loadout.h` |
| Crisp photo strength (cyd2usb) | `CRISP_CUTOFF`, `CRISP_SHARPEN` in `tools/make_assets.py` |
| Time zone, setup network name | `TZ_NY`, `AP_NAME` in `src/net.cpp` |

Note: on the `cyd` dev board the RGB LED shows blue rather than pink.

## Regenerating the art

The photos, radar background, heart shapes and angle table are generated into
`src/assets/` from `assets_src/lulla.jpg`. After changing the photo or the tint settings
at the top of `tools/make_assets.py`:

```powershell
# One-time: install Pillow
pip install pillow
# Rebuild src/assets/*.h and the preview PNGs in assets_src/
python tools/make_assets.py
```

Then build and flash.

## Layout

- `lib/core/` - pure logic (sweep, blips, shuffle bag, loadout timeline, text wrap,
  clock format, backlight, LED color, messages), unit-tested on a PC
- `src/` - board code (display, radar and loadout scenes, touch, Wi-Fi/clock,
  backlight PWM, LED)
- `src/assets/` - generated art headers (don't edit by hand)
- `tools/make_assets.py` - art generator
- `test/test_core/` - unit tests (Unity)
