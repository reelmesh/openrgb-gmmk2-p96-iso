> **⚠️ AI-generated guide** — written with AI assistance.

# OpenRGB Native Controller

This is the **recommended** way to use the GMMK2 with OpenRGB. The controller is
compiled directly into OpenRGB, so the keyboard appears as a native device
alongside your other RGB hardware.

## Why not a plugin?

OpenRGB does not export the `RGBController` C++ class symbols from its binary,
so a drop-in `.so` plugin cannot subclass `RGBController` or register a new
controller. The only supported way to add a new device is to compile the
controller into OpenRGB.

## Requirements

- OpenRGB source code
- Qt5 development packages
- hidapi development package
- Build tools: `qmake`, `make`, `g++`

On Fedora/Nobara:

```bash
sudo dnf install -y gcc-c++ qt5-qtbase-devel qt5-linguist hidapi-devel mbedtls-devel pkgconfig
```

On Debian/Ubuntu:

```bash
sudo apt update
sudo apt install build-essential qtbase5-dev qttools5-dev-tools libhidapi-dev libmbedtls-dev pkg-config
```

## Build

1. Clone OpenRGB next to this repo:

   ```bash
   cd /home/carlosm/Documents/Dev
   git clone --depth 1 https://gitlab.com/CalcProgrammer1/OpenRGB.git
   ```

2. Copy the GMMK2 controller into OpenRGB's controller tree:

   ```bash
   cp -r OpenRGB+Support/openrgb_controller/GMMK2Controller OpenRGB/Controllers/
   ```

3. Build:

   ```bash
   cd OpenRGB
   qmake OpenRGB.pro
   make -j$(nproc)
   ```

   The resulting binary is `./openrgb`.

## Install

The safest way is to install to `/usr/local/bin` without overwriting the
system package:

```bash
cd OpenRGB
sudo cp openrgb /usr/local/bin/openrgb-gmmk2
```

Then run:

```bash
/usr/local/bin/openrgb-gmmk2
```

If you want this to be your default `openrgb`, make sure `/usr/local/bin`
comes before `/usr/bin` in your `PATH`, or create a symlink:

```bash
sudo ln -sf /usr/local/bin/openrgb-gmmk2 /usr/local/bin/openrgb
```

## Verify

```bash
openrgb --list-devices
```

You should see:

```text
Glorious GMMK V2 96 ISO
  Type:           Keyboard
  Zones: 'Main Keys' 'Side LEDs'
```

## Uninstall

```bash
sudo rm /usr/local/bin/openrgb-gmmk2
```

## Keeping up with OpenRGB updates

When OpenRGB releases a new version:

1. Re-clone or pull the latest OpenRGB source.
2. Re-copy the `GMMK2Controller` directory.
3. Rebuild and reinstall.
