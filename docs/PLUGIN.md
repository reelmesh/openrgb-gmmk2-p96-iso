> **⚠️ AI-generated guide** — written with AI assistance.
>
> This plugin uses OpenRGB's public `ResourceManagerInterface` to register a
> controller. It is safer than poking internal `ResourceManager` pointers
> directly, but the plugin API can still change between OpenRGB releases.

# OpenRGB Native Plugin

The plugin runs **inside** OpenRGB and registers the GMMK2 as a local controller.
This means:

- No separate bridge process.
- The keyboard appears alongside your other RGB devices.
- You launch OpenRGB normally: `openrgb` (no `--client`).

## Requirements

- OpenRGB source code (headers needed to build)
- Qt development packages (`qtbase5-dev` or `qt6-base-dev`)
- hidapi development package (`libhidapi-dev` on Debian/Ubuntu)
- Build tools: `qmake`, `make`, `g++`

Install on Debian/Ubuntu:

```bash
sudo apt update
sudo apt install build-essential qtbase5-dev libhidapi-dev git
```

## Build

1. Clone OpenRGB next to this repo (the `.pro` file expects `../OpenRGB` by
   default):

   ```bash
   cd /home/carlosm/Documents/Dev
   git clone --depth 1 https://gitlab.com/CalcProgrammer1/OpenRGB.git
   ```

2. Build the plugin:

   ```bash
   cd OpenRGB+Support/plugin
   qmake gmmk2_openrgb_plugin.pro
   make -j$(nproc)
   ```

   This produces `libgmmk2_openrgb_plugin.so`.

## Install

Copy the plugin into OpenRGB's user plugin directory:

```bash
mkdir -p ~/.config/OpenRGB/plugins
cp libgmmk2_openrgb_plugin.so ~/.config/OpenRGB/plugins/
```

Restart OpenRGB. The keyboard should appear as **Glorious GMMK V2 96 ISO**.

## Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| Plugin not loaded | OpenRGB not looking in user plugins | Check `~/.config/OpenRGB/plugins/` exists and is readable |
| Device not detected | Firmware not flashed or wrong protocol version | Run `bridge/openrgb_gmmk2_test.py` first |
| Build fails: `hidapi.h` not found | hidapi headers missing | Install `libhidapi-dev` and verify `/usr/include/hidapi/hidapi.h` exists |
| Build fails: `OpenRGBPluginInterface.h` not found | `OPENRGB_DIR` wrong | Edit `gmmk2_openrgb_plugin.pro` and set the correct path |
| OpenRGB crashes on load | API mismatch with your OpenRGB version | Rebuild against the installed OpenRGB source |

## Uninstall

```bash
rm ~/.config/OpenRGB/plugins/libgmmk2_openrgb_plugin.so
```

## Note on the `ResourceManagerInterface`

The plugin registers the controller through
`ResourceManagerInterface::RegisterRGBController(...)`, which is part of the
public plugin API (`ResourceManagerInterface.h`). It is safer than calling
internal `ResourceManager` methods directly, but the plugin API version can still
change. If OpenRGB updates and the plugin stops loading, rebuild it against the
new OpenRGB source.
