# GMMK2 P96 ISO — OpenRGB Offset Protocol Integration

## What This Does

Adds OpenRGB support to your Vial-firmware keyboard **without** losing Vial/VIA support.
Uses a **command offset** (0x20) so OpenRGB and VIA HID commands share the same endpoint.

## Files

| File | Destination in vial-qmk tree |
|---|---|
| `firmware/openrgb_merged.h` → | `quantum/openrgb_merged.h` |
| `firmware/openrgb_merged.c` → | `quantum/openrgb_merged.c` |

## Step-by-Step

### 1. Copy Protocol Files

```bash
cp firmware/openrgb_merged.h $VIAL_QMK/quantum/
cp firmware/openrgb_merged.c $VIAL_QMK/quantum/
```

### 2. Modify Keyboard Source

Edit `keyboards/gmmk/gmmk2/p96/iso/iso.c`.

Find the existing `#ifdef RGB_MATRIX_ENABLE` block (it already contains `g_aw20216s_leds[]`, `g_led_config`, `spi_init`, etc.)

Insert the following code **inside** that `#ifdef RGB_MATRIX_ENABLE` block, at the very end before `#endif`.

See `firmware/iso_openrgb_patch.c` for the exact code to paste.

### 3. Modify Keymap Config

Edit `keyboards/gmmk/gmmk2/p96/iso/keymaps/vial/config.h`.

Add after `#define DYNAMIC_KEYMAP_LAYER_COUNT 3`:

```c
/* OpenRGB offset protocol config */
#define OPENRGB_MERGED_OFFSET 0x20
#define OPENRGB_DIRECT_MODE_STARTUP_RED 255
#define OPENRGB_DIRECT_MODE_STARTUP_GREEN 0
#define OPENRGB_DIRECT_MODE_STARTUP_BLUE 0
```

### 4. Modify Keymap Build Rules

Edit `keyboards/gmmk/gmmk2/p96/iso/keymaps/vial/rules.mk`.

Add anywhere:

```makefile
# OpenRGB coexisting with Vial
OPENRGB_MERGED_SUPPORT = yes
SRC += quantum/openrgb_merged.c
```

### 5. Build Firmware

```bash
cd $VIAL_QMK
qmk compile -kb gmmk/gmmk2/p96/iso -km vial
```

### 6. Flash Firmware

Put keyboard in DFU mode (hold **FN + Esc** while plugging in USB, or use the Vial app to trigger bootloader jump).

Then:
```bash
cp .build/gmmk_gmmk2_p96_iso_vial.bin /path/to/your/flash/method
# Or use QMK Toolbox, dfu-util, or wb32-dfu-updater
```

### 7. Test

Run the Python test client:
```bash
python3 openrgb_gmmk2_test.py
```

You should see:
- Protocol version 0x0E
- Device info with 121 LEDs
- Static color tests (red, green, blue, white)
- Rainbow animation
- Restore to breathing mode

If `openrgb_gmmk2_test.py` works but OpenRGB doesn't detect the device yet, the firmware is correct — you just need to patch OpenRGB's detector (see next section).

## What Could Go Wrong

| Problem | Likely Cause | Fix |
|---|---|---|
| `openrgb_merged.c: DRIVER_LED_TOTAL undefined` | Included before rgb_matrix headers | Already fixed in source |
| `raw_hid_receive_kb` multiply defined | Another keyboard file defines it | Remove other definition or merge |
| `id_unhandled undefined` | via.h not included early enough | Use literal `0xFF` instead of symbolic constant |
| Build fails with linker error | `r, g, b` naming conflicts with struct field `g` | Already handles this in code |
| LED colors wrong | GRB vs RGB format in AW20216S | The g_openrgb buffer is ordered `(g,r,b)` to match AW20216S wire format, which OpenRGB's QMK driver handles via `ToRGBColor()`. The python test sends `(r,g,b)` which may appear wrong if firmware doesn't swap. Test and swap if needed. |

## Verifying Vial Still Works

After flashing:
1. Open Vial app
2. Your keyboard should still appear and be fully configurable
3. Keymap editing, layers, macros should still work
4. The existing VialRGB tab will show "Unknown protocol" for RGB since OpenRGB direct mode overrides it — this is expected

## Next: OpenRGB Client Patch

Once firmware works with the Python test, patch OpenRGB to detect this keyboard. The detector must:
1. Check VID/PID `0x320F:0x505A`
2. Send offset protocol version command `0x21`
3. Expect response `0x21 0x0E`
4. Use offset commands for all subsequent communication
