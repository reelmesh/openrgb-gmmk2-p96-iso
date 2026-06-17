> **⚠️ AI-generated guide** — written with AI assistance. Flashing custom firmware
> can brick your keyboard. Make sure you know how to enter DFU recovery mode
> before proceeding.

# Firmware Integration

This guide explains how to add the offset OpenRGB protocol to the GMMK2 P96 ISO
Vial firmware.

## Files to copy

| Source | Destination in vial-qmk |
|---|---|
| `firmware/openrgb_merged.h` | `quantum/openrgb_merged.h` |
| `firmware/openrgb_merged.c` | `quantum/openrgb_merged.c` |

```bash
VIAL_QMK=/home/carlosm/vial-qmk   # adjust to your path
cp firmware/openrgb_merged.h "$VIAL_QMK/quantum/"
cp firmware/openrgb_merged.c "$VIAL_QMK/quantum/"
```

## 1. Patch the keyboard source

Edit `keyboards/gmmk/gmmk2/p96/iso/iso.c`.

Find the existing `#ifdef RGB_MATRIX_ENABLE` block (it contains
`g_aw20216s_leds[]`, `g_led_config`, `spi_init`, etc.).

Insert the code from `firmware/iso_openrgb_patch.c` at the very end of that
block, before `#endif`.

## 2. Patch the keymap config

Edit `keyboards/gmmk/gmmk2/p96/iso/keymaps/vial/config.h`.

Add after `#define DYNAMIC_KEYMAP_LAYER_COUNT 3`:

```c
/* OpenRGB offset protocol config */
#define OPENRGB_MERGED_OFFSET 0x20
#define OPENRGB_DIRECT_MODE_STARTUP_RED 255
#define OPENRGB_DIRECT_MODE_STARTUP_GREEN 0
#define OPENRGB_DIRECT_MODE_STARTUP_BLUE 0
```

## 3. Patch the keymap build rules

Edit `keyboards/gmmk/gmmk2/p96/iso/keymaps/vial/rules.mk`.

Add:

```makefile
# OpenRGB coexisting with Vial
OPENRGB_MERGED_SUPPORT = yes
SRC += quantum/openrgb_merged.c
```

## 4. Build

```bash
cd "$VIAL_QMK"
qmk compile -kb gmmk/gmmk2/p96/iso -km vial
```

The output will be at `.build/gmmk_gmmk2_p96_iso_vial.bin`.

## 5. Flash

Put the keyboard in DFU mode by holding **FN + Esc** while plugging in USB.

Then flash with the WB32 DFU updater:

```bash
# Using the included helper script
./scripts/flash_gmmk2_openrgb.sh --firmware .build/gmmk_gmmk2_p96_iso_vial.bin

# Or manually with wb32-dfu-updater_cli
wb32-dfu-updater_cli -d --download .build/gmmk_gmmk2_p96_iso_vial.bin
```

## 6. Verify

Run the Python test client:

```bash
cd bridge
sudo python3 openrgb_gmmk2_test.py
```

You should see:

- Protocol version `0x0E`
- Device info with 120 LEDs
- Static color tests
- Rainbow animation
- Breathing mode restored

If that works, the firmware is correct. You can then use either the
[bridge](BRIDGE.md) or the [plugin](PLUGIN.md).

## Recovery

If something goes wrong, hold **FN + Esc** while plugging in USB to enter DFU
mode, then reflash the original backup:

```bash
./scripts/flash_gmmk2_openrgb.sh --restore ~/gmmk2_vial_stock_backup_*.bin
```

## Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| `raw_hid_receive_kb` multiply defined | Another file defines the hook | Remove or merge the other definition |
| LED colors swapped | AW20216S expects GRB order | Swap R/G in the color buffer of `openrgb_merged.c` |
| Vial app shows "Unknown protocol" for RGB | Expected — OpenRGB direct mode overrides VialRGB | Use OpenRGB to control lighting |
