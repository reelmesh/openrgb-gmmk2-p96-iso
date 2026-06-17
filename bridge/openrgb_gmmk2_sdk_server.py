#!/usr/bin/env python3
"""
OpenRGB SDK server bridge for the GMMK2 P96 ISO with offset-protocol firmware.

This server exposes the keyboard as an OpenRGB-compatible device over TCP.
Run it, then launch OpenRGB with:

    openrgb --client 127.0.0.1:6742

The server translates OpenRGB SDK commands into our custom offset OpenRGB
protocol (commands shifted by +0x20) on the keyboard's raw HID endpoint.
"""

import colorsys
import glob
import os
import select
import socket
import struct
import time

# Force little-endian, no-alignment packing for OpenRGB SDK compatibility.
# The openrgb-python utils pack some structs with native alignment, which
# inserts padding bytes between 16-bit and 32-bit fields on x86.  The OpenRGB
# protocol (and its unpack functions) expect no padding.
_original_struct_pack = struct.pack


def _le_struct_pack(fmt, *args):
    if fmt and fmt[0] not in "@=<>!":
        fmt = "<" + fmt
    return _original_struct_pack(fmt, *args)


struct.pack = _le_struct_pack

from openrgb import utils

# ---------------------------------------------------------------------------
# Keyboard / HID config
# ---------------------------------------------------------------------------
VID = 0x320F
PID = 0x505A
PACKET_SIZE = 32
OFFSET = 0x20
LED_COUNT = 120

# Offset commands (same as openrgb_gmmk2_test.py)
GET_PROTOCOL_VERSION = OFFSET + 1
GET_QMK_VERSION      = OFFSET + 2
GET_DEVICE_INFO      = OFFSET + 3
GET_MODE_INFO        = OFFSET + 4
GET_LED_INFO         = OFFSET + 5
GET_ENABLED_MODES    = OFFSET + 6
SET_MODE             = OFFSET + 7
DIRECT_SET_SINGLE    = OFFSET + 8
DIRECT_SET_LEDS      = OFFSET + 9

SUCCESS = 50

# ---------------------------------------------------------------------------
# LED names extracted from keyboards/gmmk/gmmk2/p96/iso/iso.c
# ---------------------------------------------------------------------------
# 6 rows x 18 columns visual matrix for the main 100 key LEDs.
# Generated from keyboards/gmmk/gmmk2/p96/iso/iso.c g_led_config.point coordinates.
# 0xFFFFFFFF marks empty cells.  Side LEDs (100-119) are in a separate linear zone.
MAIN_KEY_MATRIX_MAP = [
    [  0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,  16,  17],
    [ 18,  19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35],
    [ 36,  37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,  50,  51,  52,  53],
    [ 54,  55,  56,  57,  58,  59,  60,  61,  62,  63,  64,  65,  66, 0xFFFFFFFF,  67,  68,  69, 0xFFFFFFFF],
    [ 70,  71,  72,  73,  74,  75,  76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87],
    [ 88,  89,  90, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,  91, 0xFFFFFFFF, 0xFFFFFFFF,  92,  93,  94,  95,  96,  97,  98,  99, 0xFFFFFFFF],
]

LED_NAMES = [
    "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
    "Print", "Delete", "Insert", "Page Up", "Page Down",
    "`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "Backspace",
    "Num Lock", "Num /", "Num *", "Num -",
    "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "Enter",
    "Num 7", "Num 8", "Num 9", "Num +",
    "Caps Lock", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "#",
    "Num 4", "Num 5", "Num 6",
    "Shift L", "\\", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "Shift R",
    "Up", "Num 1", "Num 2", "Num 3", "Enter R",
    "Ctrl L", "Win L", "Alt L", "Space", "Alt R", "Fn", "Ctrl R",
    "Left", "Down", "Right", "Num 0", "Num .",
    *[f"Side LED {i}" for i in range(1, 21)],
]

# OpenRGB mode ID -> (QMK rgb_matrix mode value, friendly name, uses_color)
# Value 0 is reserved (NONE).  Value 1 is SOLID_COLOR which we treat as Direct.
OPENRGB_MODES = [
    # (openrgb_mode_id, qmk_effect_value, name, has_speed, has_color)
    (1,  1,  "Direct",          False, False),   # per-LED
    (2,  1,  "Static",          False, True),
    (3,  2,  "Alphas Mods",     False, True),
    (4,  3,  "Gradient Up Down", False, True),
    (5,  4,  "Gradient L-R",    False, True),
    (6,  5,  "Breathing",       True,  True),
    (7,  6,  "Band Sat",        True,  False),
    (8,  7,  "Band Val",        True,  False),
    (9,  8,  "Pinwheel Sat",    True,  False),
    (10, 9,  "Pinwheel Val",    True,  False),
    (11, 10, "Spiral Sat",      True,  False),
    (12, 11, "Spiral Val",      True,  False),
    (13, 12, "Cycle All",       True,  False),
    (14, 13, "Cycle L-R",       True,  False),
    (15, 14, "Cycle U-D",       True,  False),
    (16, 15, "Cycle Out In",    True,  False),
    (17, 16, "Cycle Out In Dual", True, False),
    (18, 17, "Rainbow Chevron", True,  False),
    (19, 18, "Cycle Pinwheel",  True,  False),
    (20, 19, "Cycle Spiral",    True,  False),
    (21, 20, "Dual Beacon",     True,  False),
    (22, 21, "Rainbow Beacon",  True,  False),
    (23, 22, "Rainbow Pinwheels", True, False),
    (24, 23, "Raindrops",       True,  True),
    (25, 24, "Jellybean Rain",  True,  True),
    (26, 25, "Hue Breathing",   True,  False),
    (27, 26, "Hue Pendulum",    True,  False),
    (28, 27, "Hue Wave",        True,  False),
    (29, 28, "Typing Heatmap",  True,  True),
    (30, 29, "Digital Rain",    True,  True),
    (31, 30, "Reactive Simple", True,  True),
    (32, 31, "Reactive",        True,  True),
    (33, 32, "Reactive Wide",   True,  True),
    (34, 33, "Reactive Multiwide", True, True),
    (35, 34, "Reactive Cross",  True,  True),
    (36, 35, "Reactive Multicross", True, True),
    (37, 36, "Reactive Nexus",  True,  True),
    (38, 37, "Reactive Multinexus", True, True),
    (39, 38, "Splash",          True,  True),
    (40, 39, "Multisplash",     True,  True),
    (41, 40, "Solid Splash",    True,  True),
    (42, 41, "Solid Multisplash", True, True),
    (43, 42, "Pixel Rain",      True,  True),
    (44, 43, "Pixel Flow",      True,  True),
    (45, 44, "Pixel Fractal",   True,  True),
    (46, 0,  "Off",             False, False),
]


def find_hidraw(vid, pid):
    for path in glob.glob("/sys/class/hidraw/hidraw*"):
        try:
            real = os.readlink(os.path.join(path, "device"))
        except OSError:
            continue
        if f"{vid:04X}:{pid:04X}" in real or f"{vid:04x}:{pid:04x}" in real:
            dev = f"/dev/{os.path.basename(path)}"
            if os.access(dev, os.R_OK | os.O_RDWR):
                return dev
    return None


class GMMK2Bridge:
    """Low-level raw HID bridge to the keyboard."""

    def __init__(self):
        self.dev = find_hidraw(VID, PID)
        if not self.dev:
            raise RuntimeError(f"Keyboard {VID:04X}:{PID:04X} not found")
        self.fd = os.open(self.dev, os.O_RDWR)

    def tx(self, data, expect_response=False, timeout=0.5):
        buf = bytes(data) + b"\x00" * max(0, PACKET_SIZE - len(data))
        os.write(self.fd, buf)
        if not expect_response:
            return b""
        ready, _, _ = select.select([self.fd], [], [], timeout)
        if ready:
            resp = os.read(self.fd, PACKET_SIZE + 1)
            return resp[1:] if len(resp) == PACKET_SIZE + 1 and resp[0] == 0x00 else resp[:PACKET_SIZE]
        return b""

    def set_mode(self, mode, speed=127, h=0, s=255, v=255):
        """Set a built-in QMK rgb_matrix mode via our offset protocol."""
        self.tx([SET_MODE, mode, speed, h, s, v], expect_response=False)

    def set_single(self, idx, r, g, b):
        self.tx([DIRECT_SET_SINGLE, idx, r, g, b], expect_response=False)

    def set_many(self, start, colors):
        """Send one batch of DIRECT_SET_LEDS (max 9 LEDs)."""
        count = len(colors)
        if count > 9:
            raise ValueError("max 9 LEDs per batch")
        data = [DIRECT_SET_LEDS, start, count]
        for r, g, b in colors:
            data.extend([r, g, b])
        self.tx(data, expect_response=False)

    def set_all(self, colors):
        """Set all LEDs, batched 9 at a time."""
        for start in range(0, len(colors), 9):
            self.set_many(start, colors[start:start + 9])

    def close(self):
        if self.fd is not None:
            os.close(self.fd)
            self.fd = None


def rgb_to_hsv(r, g, b):
    """Return QMK-style HSV: h in 0-255, s in 0-255, v in 0-255."""
    h, s, v = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
    return int(h * 255) & 0xFF, int(s * 255) & 0xFF, int(v * 255) & 0xFF


# ---------------------------------------------------------------------------
# OpenRGB SDK server
# ---------------------------------------------------------------------------
class OpenRGBServer:
    """Minimal OpenRGB SDK server exposing the GMMK2 as one controller."""

    def __init__(self, bridge, host="0.0.0.0", port=6742):
        self.bridge = bridge
        self.host = host
        self.port = port
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.sock.bind((host, port))
        self.sock.listen(1)
        self.running = True

    def serve(self):
        print(f"OpenRGB SDK server listening on {self.host}:{self.port}")
        print(f"Device: Glorious GMMK V2 96 ISO ({LED_COUNT} LEDs)")
        print("Launch OpenRGB with: openrgb --client 127.0.0.1:6742")
        while self.running:
            conn, addr = self.sock.accept()
            print(f"OpenRGB connected from {addr}")
            try:
                self._handle_client(conn)
            except (ConnectionError, BrokenPipeError):
                pass
            except Exception as e:
                print(f"Client error: {e}")
            finally:
                try:
                    conn.close()
                except Exception:
                    pass
                print("OpenRGB disconnected")

    def _send(self, conn, device_id, packet_type, data=b""):
        header = struct.pack("<4sIII", b"ORGB", device_id, packet_type, len(data))
        conn.sendall(header + data)

    def _recv(self, conn, n):
        buf = b""
        while len(buf) < n:
            chunk = conn.recv(n - len(buf))
            if not chunk:
                raise ConnectionError("client closed connection")
            buf += chunk
        return buf

    def _handle_client(self, conn):
        protocol_version = 4

        while self.running:
            header = self._recv(conn, utils.HEADER_SIZE)
            if header == b"\x00" * utils.HEADER_SIZE:
                return
            _, device_id, packet_type, packet_size = struct.unpack("<4sIII", header)

            if packet_type == utils.PacketType.REQUEST_PROTOCOL_VERSION:
                _ = self._recv(conn, packet_size)
                self._send(conn, 0, utils.PacketType.REQUEST_PROTOCOL_VERSION,
                           struct.pack("<I", protocol_version))

            elif packet_type == utils.PacketType.SET_CLIENT_NAME:
                name = self._recv(conn, packet_size)
                print(f"  Client name: {name.decode('utf-8', errors='ignore').strip(chr(0))}")

            elif packet_type == utils.PacketType.REQUEST_CONTROLLER_COUNT:
                self._send(conn, 0, utils.PacketType.REQUEST_CONTROLLER_COUNT,
                           struct.pack("<I", 1))

            elif packet_type == utils.PacketType.REQUEST_CONTROLLER_DATA:
                _ = self._recv(conn, packet_size)
                data = self._build_controller_data(protocol_version)
                self._send(conn, 0, utils.PacketType.REQUEST_CONTROLLER_DATA, data)

            elif packet_type == utils.PacketType.RGBCONTROLLER_SETCUSTOMMODE:
                self.bridge.set_mode(1)

            elif packet_type == utils.PacketType.RGBCONTROLLER_UPDATEMODE:
                mode_data = self._recv(conn, packet_size)
                self._apply_mode(mode_data)

            elif packet_type == utils.PacketType.RGBCONTROLLER_UPDATELEDS:
                payload = self._recv(conn, packet_size)
                self._apply_update_leds(payload)

            elif packet_type == utils.PacketType.RGBCONTROLLER_UPDATEZONELEDS:
                payload = self._recv(conn, packet_size)
                self._apply_update_zone_leds(payload)

            elif packet_type == utils.PacketType.RGBCONTROLLER_UPDATESINGLELED:
                payload = self._recv(conn, packet_size)
                self._apply_update_single_led(payload)

            elif packet_type == utils.PacketType.RGBCONTROLLER_RESIZEZONE:
                _ = self._recv(conn, packet_size)

            elif packet_type == utils.PacketType.REQUEST_PROFILE_LIST:
                self._send(conn, 0, utils.PacketType.REQUEST_PROFILE_LIST,
                           struct.pack("<I", 0) + struct.pack("<H", 0))

            elif packet_type == utils.PacketType.REQUEST_PLUGIN_LIST:
                self._send(conn, 0, utils.PacketType.REQUEST_PLUGIN_LIST,
                           struct.pack("<I", 0) + struct.pack("<H", 0))

            else:
                if packet_size:
                    _ = self._recv(conn, packet_size)

    # ------------------------------------------------------------------
    # Controller data construction
    # ------------------------------------------------------------------
    def _build_controller_data(self, version):
        leds = [utils.LEDData(name=name, value=i) for i, name in enumerate(LED_NAMES)]

        zones = [
            utils.ZoneData(
                name="Main Keys",
                zone_type=utils.ZoneType.MATRIX,
                leds_min=100,
                leds_max=100,
                num_leds=100,
                mat_height=len(MAIN_KEY_MATRIX_MAP),
                mat_width=len(MAIN_KEY_MATRIX_MAP[0]),
                matrix_map=MAIN_KEY_MATRIX_MAP,
                segments=[],
                leds=leds[:100],
                colors=[utils.RGBColor(0, 0, 0) for _ in range(100)],
            ),
            utils.ZoneData(
                name="Side LEDs",
                zone_type=utils.ZoneType.LINEAR,
                leds_min=20,
                leds_max=20,
                num_leds=20,
                mat_height=0,
                mat_width=0,
                matrix_map=None,
                segments=[],
                leds=leds[100:],
                colors=[utils.RGBColor(0, 0, 0) for _ in range(20)],
            ),
        ]

        modes = []
        for mode_id, qmk_value, name, has_speed, has_color in OPENRGB_MODES:
            if name == "Direct":
                flags = utils.ModeFlags.HAS_PER_LED_COLOR
                color_mode = utils.ModeColors.PER_LED
                colors = None
            elif has_color:
                flags = utils.ModeFlags.HAS_MODE_SPECIFIC_COLOR
                if has_speed:
                    flags |= utils.ModeFlags.HAS_SPEED
                color_mode = utils.ModeColors.MODE_SPECIFIC
                colors = [utils.RGBColor(255, 0, 0)]
            else:
                flags = utils.ModeFlags(0)
                if has_speed:
                    flags |= utils.ModeFlags.HAS_SPEED
                color_mode = utils.ModeColors.NONE
                colors = None

            modes.append(utils.ModeData(
                id=mode_id,
                name=name,
                value=qmk_value,
                flags=flags,
                speed_min=0 if has_speed else None,
                speed_max=255 if has_speed else None,
                brightness_min=None,
                brightness_max=None,
                colors_min=1 if has_color else None,
                colors_max=1 if has_color else None,
                speed=127 if has_speed else None,
                brightness=None,
                direction=None,
                color_mode=color_mode,
                colors=colors,
            ))

        controller = utils.ControllerData(
            name="Glorious GMMK V2 96 ISO",
            metadata=utils.MetaData(
                vendor="Glorious",
                description="OpenRGB+Support offset-protocol bridge",
                version="0.9+offset",
                serial="",
                location="",
            ),
            device_type=utils.DeviceType.KEYBOARD,
            leds=leds,
            zones=zones,
            modes=modes,
            colors=[utils.RGBColor(0, 0, 0) for _ in range(LED_COUNT)],
            active_mode=0,  # Direct
        )
        return controller.pack(version)

    # ------------------------------------------------------------------
    # Mode / color application
    # ------------------------------------------------------------------
    def _apply_mode(self, data):
        """Parse a ModeData packet and switch the keyboard mode."""
        it = iter(data)
        _ = utils.parse_var("I", it)   # total size
        mode_id = utils.parse_var("i", it)
        name = utils.parse_string(it)
        value = utils.parse_var("i", it)
        flags = utils.ModeFlags(utils.parse_var("I", it))

        print(f"  Mode change: {name!r} (id={mode_id}, value={value})")

        if name.lower() == "off":
            self.bridge.set_mode(0)
            return

        if value == 1 and name.lower() == "direct":
            # Per-LED control: just enter direct mode, colors come via UPDATELEDS.
            self.bridge.set_mode(1)
            return

        # Read optional mode fields to extract speed and color.
        speed = 127
        color = (255, 0, 0)
        try:
            speed_min = utils.parse_var("I", it)
            speed_max = utils.parse_var("I", it)
            _ = utils.parse_var("I", it)  # brightness_min
            _ = utils.parse_var("I", it)  # brightness_max
            _ = utils.parse_var("I", it)  # colors_min
            _ = utils.parse_var("I", it)  # colors_max
            if utils.ModeFlags.HAS_SPEED in flags:
                speed = utils.parse_var("I", it)
            else:
                _ = utils.parse_var("I", it)
            _ = utils.parse_var("I", it)  # brightness
            _ = utils.parse_var("I", it)  # direction
            _ = utils.parse_var("I", it)  # color_mode
            num_colors = utils.parse_var("H", it)
            if num_colors:
                r = next(it)
                g = next(it)
                b = next(it)
                _ = next(it)  # padding
                color = (r, g, b)
                print(f"  Mode color: {color}, speed: {speed}")
        except StopIteration:
            pass

        h, s, v = rgb_to_hsv(*color)
        self.bridge.set_mode(value, speed=speed, h=h, s=s, v=v)

    def _colors_from_payload(self, payload, offset):
        """Parse a list of RGBx colors from a payload starting at offset."""
        count = struct.unpack_from("<H", payload, offset)[0]
        colors = []
        for i in range(count):
            base = offset + 2 + i * 4
            r, g, b, _ = struct.unpack_from("<BBBB", payload, base)
            colors.append((r, g, b))
        return colors

    def _apply_update_leds(self, payload):
        colors = self._colors_from_payload(payload, 4)
        if colors:
            self.bridge.set_all(colors)

    def _apply_update_zone_leds(self, payload):
        zone_id = struct.unpack_from("<i", payload, 4)[0]
        colors = self._colors_from_payload(payload, 8)
        if colors:
            self.bridge.set_all(colors)

    def _apply_update_single_led(self, payload):
        led_id = struct.unpack_from("<i", payload, 0)[0]
        r, g, b, _ = struct.unpack_from("<BBBB", payload, 4)
        self.bridge.set_single(led_id, r, g, b)

    def stop(self):
        self.running = False
        try:
            self.sock.shutdown(socket.SHUT_RDWR)
        except Exception:
            pass
        self.sock.close()


def main():
    bridge = GMMK2Bridge()
    try:
        server = OpenRGBServer(bridge)
        server.serve()
    finally:
        bridge.close()


if __name__ == "__main__":
    main()
