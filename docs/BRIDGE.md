> **⚠️ AI-generated guide** — written with AI assistance.

# OpenRGB SDK Bridge

The bridge is a small Python server that translates OpenRGB SDK TCP commands
into our offset-protocol HID packets. It is the fastest way to use the keyboard
with OpenRGB, and it provides LED View and zones.

## What it exposes

- **Device name**: `Glorious GMMK V2 96 ISO`
- **Zones**:
  - `Main Keys` — 100 LEDs as a 6×18 matrix (LED View)
  - `Side LEDs` — 20 LEDs as a linear strip
- **LEDs**: 120 named LEDs
- **Modes**: 46 OpenRGB-compatible modes

## Requirements

```bash
pip install openrgb-pylib
```

The bridge must run as root because it opens `/dev/hidraw*`.

## Run manually

```bash
cd bridge
./start_openrgb_bridge.sh
```

Then launch OpenRGB in client mode:

```bash
openrgb --client 127.0.0.1:6742
```

## Run as a systemd service

```bash
sudo cp openrgb-bridge.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now openrgb-bridge
```

Check status:

```bash
sudo systemctl status openrgb-bridge
sudo journalctl -u openrgb-bridge -f
```

## Test from the command line

```bash
openrgb --client 127.0.0.1:6742 --list-devices
openrgb --client 127.0.0.1:6742 --device 0 --mode Static --color 255,0,0
openrgb --client 127.0.0.1:6742 --device 0 --mode Breathing --color 0,0,255
```

## Test from Python

```python
from openrgb import OpenRGBClient
from openrgb.utils import RGBColor

c = OpenRGBClient('127.0.0.1', 6742, 'test', protocol_version=4)
d = c.devices[0]

# All keys red
d.set_color(RGBColor(255, 0, 0))

# Main keys green, side LEDs blue
d.zones[0].set_color(RGBColor(0, 255, 0))
d.zones[1].set_color(RGBColor(0, 0, 255))
```

## Known limitations

- `openrgb --client` only shows SDK bridge devices. Your other local RGB
  devices are hidden until you restart OpenRGB without `--client`.
- The plugin (see [PLUGIN.md](PLUGIN.md)) avoids this limitation.
