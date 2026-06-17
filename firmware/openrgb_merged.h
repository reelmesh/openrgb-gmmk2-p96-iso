/* Copyright 2020 Kasper / 2025 OpenRGB+Support
 *
 * OpenRGB protocol handler that coexists with VIA/Vial firmware.
 * Commands use an offset (default 0x20) so they don't collide with
 * VIA protocol IDs (0x01-0x13) or Vial prefix (0xFE).
 *
 * Integration (in your keyboard .c file):
 *   1) #include "quantum/openrgb_merged.h"
 *   2) Implement raw_hid_receive_kb() to call openrgb_merged_handle()
 *   3) Implement rgb_matrix_indicators_advanced_kb() to apply colors
 *   4) In keymaps/<name>/rules.mk:   SRC += quantum/openrgb_merged.c
 *   5) In keymaps/<name>/config.h:   #define OPENRGB_MERGED_OFFSET 0x20
 *   6) In quantum/via.c raw_hid_receive, add early-intercept block
 *      (see patch/ for the snippet)
 */

#pragma once

#include <stdbool.h>

#ifndef RAW_ENABLE
#    error "RAW_ENABLE is required for OpenRGB merged support"
#endif

#if !defined(OPENRGB_MERGED_OFFSET)
#    define OPENRGB_MERGED_OFFSET 0x20
#endif

/* Protocol version — bumped to distinguish from stock QMK OpenRGB (0x0B..0x0D) */
#define OPENRGB_PROTOCOL_VERSION  0x0E

/* HID packet size (matches VIA raw HID endpoint) */
#define OPENRGB_RAW_EPSIZE        32

/* Command IDs — offset by OPENRGB_MERGED_OFFSET on the wire */
enum {
    OPENRGB_GET_PROTOCOL_VERSION     = 1,
    OPENRGB_GET_QMK_VERSION          = 2,
    OPENRGB_GET_DEVICE_INFO          = 3,
    OPENRGB_GET_MODE_INFO            = 4,
    OPENRGB_GET_LED_INFO             = 5,
    OPENRGB_GET_ENABLED_MODES        = 6,
    OPENRGB_SET_MODE                 = 7,
    OPENRGB_DIRECT_MODE_SET_SINGLE   = 8,
    OPENRGB_DIRECT_MODE_SET_LEDS     = 9,
};

/* Status codes returned in wire packets */
enum {
    OPENRGB_FAILURE        = 25,
    OPENRGB_SUCCESS        = 50,
    OPENRGB_END_OF_MESSAGE = 100,
};

/*
 * Global direct-mode state.
 * Set by openrgb_merged_handle() when the host enters direct mode.
 * Read by rgb_matrix_indicators_advanced_kb() to override built-in effects.
 */
extern bool openrgb_direct_mode_active;

/* LED-count fallback — keyboard config should define RGB_MATRIX_LED_COUNT */
#ifndef RGB_MATRIX_LED_COUNT
#    define RGB_MATRIX_LED_COUNT 121  /* GMMK2 P96 ISO default */
#endif

/*
 * Direct-mode colour buffer.
 * Stored in standard RGB order (r, g, b); the wire protocol carries RGB.
 */
extern RGB g_openrgb_direct_mode_colors[RGB_MATRIX_LED_COUNT];

/*
 * Handle an incoming raw-HID packet that falls in the OpenRGB offset range.
 *
 * Writes the response directly into data[] so the caller can raw_hid_send() it.
 *
 * Returns:  true   → caller should raw_hid_send(data, length)
 *           false  → caller should NOT send (DIRECT_MODE_SET_LEDS is fire-and-forget)
 *
 * If the command byte is outside [OPENRGB_MERGED_OFFSET, ...), the function is a
 * no-op and returns false — the caller should pass the packet to VIA.
 */
bool openrgb_merged_handle(uint8_t *data, uint8_t length);

/**
 * Helper for via.c early-intercept block:
 * Returns true if the command byte is one that should be caught before VIA's switch.
 */
static inline bool openrgb_is_offset_command(uint8_t cmd_byte) {
    return cmd_byte >= OPENRGB_MERGED_OFFSET;
}
