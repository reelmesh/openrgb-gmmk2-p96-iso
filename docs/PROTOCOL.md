# Offset OpenRGB Protocol

> **AI-generated reference** — written with AI assistance, not reviewed by the
> OpenRGB or QMK maintainers.

This document describes the custom protocol used by the firmware patch in
`firmware/`. It is the standard QMK-OpenRGB protocol with **all command IDs
shifted up by `0x20`** to avoid colliding with VIA/QMK commands on the same
RAW HID endpoint.

## Why offset?

VIA/QMK and OpenRGB both use RAW HID. Their command IDs overlap:

```text
VIA:     0x01 = get_protocol_version
OpenRGB: 0x01 = get_protocol_version
```

Enabling both at the same time would cause VIA to intercept OpenRGB packets or
vice versa. By adding `0x20` to every OpenRGB command, VIA sees commands in the
`0x21-0x29` range as unknown and forwards them to the keyboard's
`raw_hid_receive_kb()` hook.

## Command table

| Name | Original | Offset used |
|---|---|---|
| `GET_PROTOCOL_VERSION` | `0x01` | `0x21` |
| `GET_QMK_VERSION` | `0x02` | `0x22` |
| `GET_DEVICE_INFO` | `0x03` | `0x23` |
| `GET_MODE_INFO` | `0x04` | `0x24` |
| `GET_LED_INFO` | `0x05` | `0x25` |
| `GET_ENABLED_MODES` | `0x06` | `0x26` |
| `SET_MODE` | `0x07` | `0x27` |
| `DIRECT_MODE_SET_SINGLE_LED` | `0x08` | `0x28` |
| `DIRECT_MODE_SET_LEDS` | `0x09` | `0x29` |

## Packet format

All packets are **32 bytes** on RAW HID (no report ID prefix on the GMMK2).

### Request: Get Protocol Version

```text
Byte 0:  0x21
Byte 1+: 0x00
```

### Response

```text
Byte 0:  0x21  (echo of command)
Byte 1:  0x0E  (protocol version reported by this implementation)
Byte 31: 0x64  (OPENRGB_END_OF_MESSAGE = 100)
```

### Request: Direct Mode Set Single LED

```text
Byte 0: 0x28
Byte 1: LED index (0-119)
Byte 2: Red
Byte 3: Green
Byte 4: Blue
Byte 5+: 0x00
```

### Request: Direct Mode Set Multiple LEDs

```text
Byte 0: 0x29
Byte 1: First LED index
Byte 2: Count (max 9 because (32 - 3) / 3 = 9)
Byte 3-5:   RGB of first LED
Byte 6-8:   RGB of second LED
...
```

Batch commands do **not** carry `END_OF_MESSAGE` on the response. The client
must handle timing internally.

### Request: Set Mode

```text
Byte 0: 0x27
Byte 1: Mode index
Byte 2: Speed
Byte 3: Hue
Byte 4: Saturation
Byte 5: Value
Byte 6+: 0x00
```

When the mode index corresponds to Direct (`0x01`), the firmware switches into
OpenRGB direct mode and uses `g_openrgb_direct_mode_colors[]`. For native QMK
effect modes, it calls `rgb_matrix_mode_noeeprom()` and `rgb_matrix_enable_noeeprom()`.

## Firmware integration

The handler lives in `firmware/openrgb_merged.c`. It is called from
`raw_hid_receive_kb()` in the keyboard's `iso.c` (see
`firmware/iso_openrgb_patch.c`).

Key points:

- Only commands in the `0x21-0x29` range are handled.
- All other commands return `false` so VIA/Vial keeps control.
- The handler saves the incoming packet before clearing the response buffer,
  because the standard implementation's `memset` was zeroing incoming
  parameters.
- `SET_MODE` performs a disable/enable cycle on the RGB matrix task to reset
  its state machine.
