#!/usr/bin/env python3
"""
OpenRGB test client for the GMMK2 P96 ISO with offset-protocol firmware.
Speaks the offset OpenRGB protocol (commands shifted by 0x20) over raw HID.
"""

import math
import os
import glob
import select
import time

# --- Config ---
VID = 0x320F
PID = 0x505A
OFFSET = 0x20  # Must match OPENRGB_MERGED_OFFSET in firmware
PACKET_SIZE = 32

# Offset commands
GET_PROTOCOL_VERSION = OFFSET + 1
GET_QMK_VERSION = OFFSET + 2
GET_DEVICE_INFO = OFFSET + 3
GET_MODE_INFO = OFFSET + 4
GET_LED_INFO = OFFSET + 5
GET_ENABLED_MODES = OFFSET + 6
SET_MODE = OFFSET + 7
DIRECT_SET_SINGLE = OFFSET + 8
DIRECT_SET_LEDS = OFFSET + 9

FAILURE = 25
SUCCESS = 50
END_OF_MESSAGE = 100


def find_hidraw(vid, pid):
    for path in glob.glob("/sys/class/hidraw/hidraw*"):
        try:
            real = os.readlink(os.path.join(path, "device"))
        except OSError:
            continue
        if f"{vid:04X}:{pid:04X}" in real or f"{vid:04x}:{pid:04x}" in real:
            hidraw = f"/dev/{os.path.basename(path)}"
            if os.access(hidraw, os.R_OK | os.W_OK):
                return hidraw
    return None


def read_with_timeout(fd, size, timeout_sec=2.0):
    ready, _, _ = select.select([fd], [], [], timeout_sec)
    if ready:
        return os.read(fd, size)
    return b""


def transaction(fd, data, retries=5, expect_response=True):
    """Send a packet and optionally read the response.

    DIRECT_MODE_SET_LEDS is fire-and-forget on the firmware side, so callers
    should pass expect_response=False to avoid waiting for a reply that never
    comes.
    """
    buf = bytes(data) + b'\x00' * max(0, PACKET_SIZE - len(data))
    os.write(fd, buf)

    if not expect_response:
        return b""

    for _ in range(retries):
        resp = read_with_timeout(fd, PACKET_SIZE + 1, timeout_sec=0.3)
        if resp:
            # Strip report-ID byte if present (hidraw sometimes prefixes 0x00)
            if len(resp) == PACKET_SIZE + 1 and resp[0] == 0x00:
                return resp[1:]
            return resp[:PACKET_SIZE] if len(resp) >= PACKET_SIZE else resp
    return b""


def get_protocol_version(fd):
    print("\n[GET_PROTOCOL_VERSION]")
    resp = transaction(fd, [GET_PROTOCOL_VERSION])
    if resp and resp[0] == GET_PROTOCOL_VERSION:
        print(f"  Protocol version: 0x{resp[1]:02X} ({resp[1]})")
        return resp[1]
    print(f"  Unexpected: {resp.hex() if resp else 'no response'}")
    return None


def get_qmk_version(fd):
    print("\n[GET_QMK_VERSION]")
    resp = transaction(fd, [GET_QMK_VERSION])
    if resp and resp[0] == GET_QMK_VERSION:
        ver = bytes(resp[1:]).decode('latin-1', errors='ignore').rstrip('\x00')
        print(f"  QMK Version: {ver}")
        return ver
    return None


def get_device_info(fd):
    """Returns (led_count, key_count, product, manufacturer)."""
    print("\n[GET_DEVICE_INFO]")
    resp = transaction(fd, [GET_DEVICE_INFO])
    if resp and resp[0] == GET_DEVICE_INFO:
        leds = resp[1]
        keys = resp[2]
        tail = bytes(resp[3:]).split(b'\x00')
        prod = tail[0].decode('latin-1', errors='ignore') if tail else ''
        mfg = tail[1].decode('latin-1', errors='ignore') if len(tail) > 1 else ''
        print(f"  LEDs: {leds}, Keys: {keys}")
        print(f"  Product: {prod}")
        print(f"  Manufacturer: {mfg}")
        return leds, keys, prod, mfg
    return None


def get_mode_info(fd):
    print("\n[GET_MODE_INFO]")
    resp = transaction(fd, [GET_MODE_INFO])
    if resp and resp[0] == GET_MODE_INFO:
        mode = resp[1]
        speed = resp[2]
        h, s, v = resp[3], resp[4], resp[5]
        print(f"  Mode: {mode}, Speed: {speed}, HSV: ({h}, {s}, {v})")
        return mode, speed, h, s, v
    return None


def get_enabled_modes(fd):
    print("\n[GET_ENABLED_MODES]")
    resp = transaction(fd, [GET_ENABLED_MODES])
    if resp and resp[0] == GET_ENABLED_MODES:
        # Last byte is END_OF_MESSAGE (100); exclude it
        modes = [b for b in resp[1:-1] if b != 0]
        print(f"  OpenRGB mode IDs: {modes}")
        return modes
    return None


def set_direct_mode(fd):
    """Enter OpenRGB direct mode (mode 1)."""
    print("\n[SET_MODE -> Direct]")
    # Standard OpenRGB SET_MODE: [cmd, mode, speed, hue, sat, val]
    resp = transaction(fd, [SET_MODE, 1, 0, 0, 0, 0])
    if resp and resp[0] == SET_MODE:
        status = resp[PACKET_SIZE - 2]
        print(f"  Status: {'SUCCESS' if status == SUCCESS else f'FAILURE({status})'}")
        return status == SUCCESS
    return False


def set_single_led(fd, led_idx, r, g, b):
    resp = transaction(fd, [DIRECT_SET_SINGLE, led_idx, r, g, b])
    if resp and resp[0] == DIRECT_SET_SINGLE:
        return resp[PACKET_SIZE - 2] == SUCCESS
    return False


def set_all_leds(fd, color, total_leds):
    """Set all LEDs to the same color, batching 9 LEDs per packet."""
    r, g, b = color
    print(f"\n[SET_ALL_LEDS -> RGB({r}, {g}, {b})]")
    batch = 9  # floor((32 - 3) / 3) = 9 LEDs per packet

    for start in range(0, total_leds, batch):
        count = min(batch, total_leds - start)
        data = [DIRECT_SET_LEDS, start, count]
        for _ in range(count):
            data.extend(color)
        transaction(fd, data, expect_response=False)


def rainbow_test(fd, total_leds, duration_sec=5):
    """Animate a rainbow sweep.  Uses a simplified HSV→RGB conversion
       (fast piecewise-linear, not perceptual-quality)."""
    print(f"\n[RAINBOW TEST for {duration_sec}s]")
    set_direct_mode(fd)
    start = time.time()
    batch = 9
    target_frame_time = 1.0 / 30  # cap at ~30 FPS so we don't flood the HID stack

    while time.time() - start < duration_sec:
        frame_start = time.time()
        t = frame_start - start
        for start_led in range(0, total_leds, batch):
            count = min(batch, total_leds - start_led)
            data = [DIRECT_SET_LEDS, start_led, count]
            for i in range(count):
                led = start_led + i
                hue = (t * 60 + led * 3) % 360
                hh = hue / 60.0
                x = int(255 * (1 - abs(hh % 2 - 1)))
                r, g, b = [
                    (255, x, 0), (x, 255, 0), (0, 255, x),
                    (0, x, 255), (x, 0, 255), (255, 0, x),
                ][int(hh) % 6]
                data.extend([r, g, b])
            transaction(fd, data, expect_response=False)

        elapsed = time.time() - frame_start
        sleep_for = target_frame_time - elapsed
        if sleep_for > 0:
            time.sleep(sleep_for)


def main():
    print("=" * 60)
    print("OpenRGB GMMK2 P96 ISO Test Client")
    print(f"VID={VID:04X}, PID={PID:04X}, Offset=0x{OFFSET:02X}")
    print("=" * 60)

    dev = find_hidraw(VID, PID)
    if not dev:
        print("ERROR: Could not find hidraw device.  Try: sudo python3 ...")
        print("Available hidraw:")
        for hr in sorted(glob.glob("/dev/hidraw*")):
            print(f"  {hr} (r={os.access(hr, os.R_OK)}, w={os.access(hr, os.W_OK)})")
        return 1

    print(f"Using: {dev}")
    fd = os.open(dev, os.O_RDWR)

    try:
        proto = get_protocol_version(fd)
        if proto is None:
            print("WARNING: No protocol version response.  Offset firmware flashed?\n")
            # Continue anyway — maybe firmware is reporting differently

        get_qmk_version(fd)
        info = get_device_info(fd)
        if info:
            total_leds = info[0]
        else:
            total_leds = 121  # fallback for GMMK2 P96 ISO
            print(f"  (using fallback: {total_leds} LEDs)")

        get_mode_info(fd)
        get_enabled_modes(fd)

        # ---- Static colour tests ----
        print("\n--- Static colour tests ---")
        set_direct_mode(fd)
        time.sleep(0.1)

        for name, color in [
            ("RED", (255, 0, 0)),
            ("GREEN", (0, 255, 0)),
            ("BLUE", (0, 0, 255)),
            ("WHITE", (255, 255, 255)),
        ]:
            print(f"\nAll {name}")
            set_all_leds(fd, color, total_leds)
            time.sleep(2)

        # ---- Rainbow animation ----
        rainbow_test(fd, total_leds, duration_sec=5)

        # ---- Restore breathing mode (OpenRGB mode 5) ----
        print("\n--- Restore breathing mode ---")
        # Standard OpenRGB order: [cmd, mode, speed, hue, sat, val]
        resp = transaction(fd, [SET_MODE, 5, 127, 0, 255, 255])
        if resp:
            status = resp[PACKET_SIZE - 2]
            print(f"  Status: {'SUCCESS' if status == SUCCESS else f'code={status}'}")

    except KeyboardInterrupt:
        print("\nInterrupted.")
    finally:
        os.close(fd)
        print("\nDone.")


if __name__ == "__main__":
    exit(main())
