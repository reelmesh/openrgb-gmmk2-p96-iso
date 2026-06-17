> **⚠️ AI-generated project disclosure**
>
> This repository was created with substantial assistance from AI coding tools
> (Large Language Models). The primary author is not a professional firmware or
> C++ developer. The code is provided as-is for experimentation, education, and
> as a reference for the OpenRGB maintainers or anyone who wants to turn it into
> a proper upstream contribution. Use at your own risk.

# OpenRGB Support for GMMK2 P96 ISO

Adds **OpenRGB** control to the **Glorious GMMK2 P96 ISO** keyboard while keeping
**Vial** fully functional. It uses an offset-protocol technique so both OpenRGB
and Vial/QMK can share the same RAW HID endpoint without colliding on command
IDs.

This project contains:

- A **Vial/QMK firmware patch** that implements the offset OpenRGB protocol.
- An **OpenRGB controller** that is compiled directly into OpenRGB, making the
  keyboard appear as a native device alongside your other RGB hardware.
- An **OpenRGB SDK bridge** (Python) for quick testing without recompiling.
- An **experimental plugin** (does **not** load in stock OpenRGB because
  OpenRGB does not export the `RGBController` symbols required by plugins).

## Hardware

| Item | Value |
|---|---|
| Keyboard | Glorious GMMK2 P96 ISO |
| MCU | WB32F3G71 (ARM Cortex-M3) |
| LED driver | AW20216S (2 chips, 121 LEDs) |
| VID / PID | `0x320F` / `0x505A` |
| Firmware base | [vial-kb/vial-qmk](https://github.com/vial-kb/vial-qmk) |

## Repository layout

```text
.
├── firmware/                       # Vial/QMK firmware patch
│   ├── openrgb_merged.h
│   ├── openrgb_merged.c
│   └── iso_openrgb_patch.c
├── openrgb_controller/             # OpenRGB native controller
│   └── GMMK2Controller/
│       ├── GMMK2Controller.h
│       ├── GMMK2Controller.cpp
│       ├── GMMK2ControllerDetect.cpp
│       ├── RGBController_GMMK2.h
│       └── RGBController_GMMK2.cpp
├── bridge/                         # Python SDK bridge (optional)
│   ├── openrgb_gmmk2_sdk_server.py
│   ├── openrgb_gmmk2_test.py
│   └── start_openrgb_bridge.sh
├── plugin_experimental/            # Drop-in plugin (does not load, see below)
│   └── ...
├── scripts/
│   └── flash_gmmk2_openrgb.sh
├── docs/
│   ├── PROTOCOL.md
│   ├── FIRMWARE.md
│   ├── CONTROLLER.md
│   ├── BRIDGE.md
│   └── PLUGIN.md
├── openrgb-bridge.service
├── LICENSE
├── CONTRIBUTING.md
└── README.md
```

## Quick start

1. **Flash the firmware** (see [`docs/FIRMWARE.md`](docs/FIRMWARE.md)).
2. **Build OpenRGB with the GMMK2 controller** (recommended):
   ```bash
   cd /home/carlosm/Documents/Dev
   git clone --depth 1 https://gitlab.com/CalcProgrammer1/OpenRGB.git
   cp -r OpenRGB+Support/openrgb_controller/GMMK2Controller OpenRGB/Controllers/
   cd OpenRGB
   qmake OpenRGB.pro
   make -j$(nproc)
   sudo cp openrgb /usr/local/bin/openrgb-gmmk2
   # Use /usr/local/bin/openrgb-gmmk2 or add it to your PATH before /usr/bin/openrgb
   ```
3. **Or run the Python bridge** for quick testing without compiling:
   ```bash
   ./bridge/start_openrgb_bridge.sh
   openrgb --client 127.0.0.1:6742
   ```

See [`docs/CONTROLLER.md`](docs/CONTROLLER.md) for full build and install
instructions.

## How it works

Both VIA/QMK and OpenRGB want to use the RAW HID endpoint (`/dev/hidraw*`).
Their command IDs collide:

```text
VIA:     0x01 = get_protocol_version
OpenRGB: 0x01 = get_protocol_version
```

The original QMK-OpenRGB fork solved this by forbidding VIA and OpenRGB from
being enabled at the same time. This project instead **offsets every OpenRGB
command by `0x20`**:

| OpenRGB original | Offset value | Handler |
|---|---|---|
| `0x01` GET_PROTOCOL_VERSION | `0x21` | Our hook |
| `0x02` GET_QMK_VERSION | `0x22` | Our hook |
| ... | ... | ... |
| `0x09` DIRECT_MODE_SET_LEDS | `0x29` | Our hook |

When VIA receives an unknown command, it calls `raw_hid_receive_kb()`, a weak
symbol hook that keyboards can override. We intercept offset commands there and
let all other commands pass through to VIA/Vial as usual.

See [`docs/PROTOCOL.md`](docs/PROTOCOL.md) for full packet formats.

## Features

- **Vial keeps working** — keymap, layers, macros, and VialRGB are unaffected.
- **46 OpenRGB modes**:
  Direct, Static, Alphas Mods, Gradient Up Down, Gradient L-R, Breathing,
  Band Sat, Band Val, Pinwheel Sat, Pinwheel Val, Spiral Sat, Spiral Val,
  Cycle All, Cycle L-R, Cycle U-D, Cycle Out In, Cycle Out In Dual,
  Rainbow Chevron, Cycle Pinwheel, Cycle Spiral, Dual Beacon, Rainbow Beacon,
  Rainbow Pinwheels, Raindrops, Jellybean Rain, Hue Breathing, Hue Pendulum,
  Hue Wave, Typing Heatmap, Digital Rain, Reactive Simple, Reactive,
  Reactive Wide, Reactive Multiwide, Reactive Cross, Reactive Multicross,
  Reactive Nexus, Reactive Multinexus, Splash, Multisplash, Solid Splash,
  Solid Multisplash, Pixel Rain, Pixel Flow, Pixel Fractal, Off.
- **2 zones**:
  - **Main Keys** — 100 LEDs arranged as a 6×18 matrix for OpenRGB LED View.
  - **Side LEDs** — 20 LEDs as a linear strip.
- **120 named LEDs** including every ISO key and the 20 side underglow LEDs.

![OpenRGB LED View screenshot](screenshots/OpenRGB_GMMK2-layout.png)

![Photo of the GMMK2 P96 ISO with the example layout colors](screenshots/Photo_Example_Layout.jpg)

## Important caveats

- **AI-generated**: The code was written with AI assistance and has not been
  reviewed by an experienced OpenRGB or QMK maintainer.
- **Compiled controller**: The native integration requires building a custom
  OpenRGB binary. It cannot be installed as a simple drop-in plugin because
  OpenRGB does not export the `RGBController` C++ class symbols that plugins
  would need to subclass.
- **No upstream guarantee**: This is an independent project. It is not endorsed
  by or affiliated with OpenRGB, Glorious, or Vial.

## License

Protocol code is based on [Kasper's QMK-OpenRGB](https://github.com/Kasper24/QMK-OpenRGB)
(GPL v2). All modifications and the Python/C++ code in this repository are also
released under **GPL v2**. See [`LICENSE`](LICENSE).

## Acknowledgements

- [OpenRGB](https://openrgb.org/) by Adam Honse / CalcProgrammer1
- [Vial](https://get.vial.today/) and [QMK](https://qmk.fm/)
- [Kasper's QMK-OpenRGB](https://github.com/Kasper24/QMK-OpenRGB) protocol reference
- Generated with assistance from AI coding tools
