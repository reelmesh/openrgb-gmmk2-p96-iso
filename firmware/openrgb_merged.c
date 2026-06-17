/* Copyright 2020 Kasper / 2025 OpenRGB+Support
 *
 * OpenRGB protocol handler that coexists with VIA/Vial.
 *
 * Commands use an offset (default 0x20) so they don't collide with
 * VIA protocol IDs (0x01-0x13) or Vial prefix (0xFE).
 *
 * Integration summary:
 *   1) Copy this file + openrgb_merged.h → quantum/
 *   2) In keymaps/<name>/rules.mk:   SRC += quantum/openrgb_merged.c
 *   3) In keymaps/<name>/config.h:   #define OPENRGB_MERGED_OFFSET 0x20
 *   4) In your keyboard .c file:
 *        #include "quantum/openrgb_merged.h"
 *        void raw_hid_receive_kb(uint8_t *data, uint8_t length) {
 *            if (openrgb_merged_handle(data, length)) return;
 *            data[0] = 0xFF; // id_unhandled
 *        }
 *        bool rgb_matrix_indicators_advanced_kb(uint8_t led_min, uint8_t led_max) {
 *            if (openrgb_direct_mode_active) {
 *                for (uint8_t i = led_min; i < led_max && i < RGB_MATRIX_LED_COUNT; i++) {
 *                    rgb_matrix_set_color(i,
 *                        g_openrgb_direct_mode_colors[i].r,
 *                        g_openrgb_direct_mode_colors[i].g,
 *                        g_openrgb_direct_mode_colors[i].b);
 *                }
 *            }
 *            return false;  // terminal — replaces, does not stack, indicator effects
 *        }
 *   5) In quantum/via.c raw_hid_receive, add early-intercept block
 *      (see patch/gmmk2_p96_iso_openrgb.patch)
 */

#include <string.h>
#include <stdbool.h>
#include "version.h"
#include "quantum.h"
#include "openrgb_merged.h"
#include "raw_hid.h"
#include "color.h"

/* ---- Default startup colour (applied before OpenRGB sends anything) ---- */

#if !defined(OPENRGB_DIRECT_MODE_STARTUP_RED)
#    define OPENRGB_DIRECT_MODE_STARTUP_RED   255
#endif
#if !defined(OPENRGB_DIRECT_MODE_STARTUP_GREEN)
#    define OPENRGB_DIRECT_MODE_STARTUP_GREEN   0
#endif
#if !defined(OPENRGB_DIRECT_MODE_STARTUP_BLUE)
#    define OPENRGB_DIRECT_MODE_STARTUP_BLUE    0
#endif

RGB g_openrgb_direct_mode_colors[RGB_MATRIX_LED_COUNT] = {
    [0 ... RGB_MATRIX_LED_COUNT - 1] = {
        OPENRGB_DIRECT_MODE_STARTUP_RED,
        OPENRGB_DIRECT_MODE_STARTUP_GREEN,
        OPENRGB_DIRECT_MODE_STARTUP_BLUE
    }
};

bool openrgb_direct_mode_active = false;

/* ---- Effect-mode mapping (OpenRGB mode ID → QMK rgb_matrix mode) ----

   All effects listed below are enabled in the GMMK2 P96 ISO build.
   If a keyboard disables certain effects via info.json, the host may
   receive mode IDs that return OPENRGB_FAILURE on SET_MODE — the host
   is expected to handle this gracefully. */

static const uint8_t openrgb_effect_map[] = {
    RGB_MATRIX_NONE,                       /*  0  placeholder                 */
    RGB_MATRIX_SOLID_COLOR,                /*  1  OpenRGB Direct / solid     */
    RGB_MATRIX_ALPHAS_MODS,                /*  2                             */
    RGB_MATRIX_GRADIENT_UP_DOWN,           /*  3                             */
    RGB_MATRIX_GRADIENT_LEFT_RIGHT,        /*  4                             */
    RGB_MATRIX_BREATHING,                  /*  5                             */
    RGB_MATRIX_BAND_SAT,                   /*  6                             */
    RGB_MATRIX_BAND_VAL,                   /*  7                             */
    RGB_MATRIX_BAND_PINWHEEL_SAT,          /*  8                             */
    RGB_MATRIX_BAND_PINWHEEL_VAL,          /*  9                             */
    RGB_MATRIX_BAND_SPIRAL_SAT,            /* 10                             */
    RGB_MATRIX_BAND_SPIRAL_VAL,            /* 11                             */
    RGB_MATRIX_CYCLE_ALL,                  /* 12                             */
    RGB_MATRIX_CYCLE_LEFT_RIGHT,           /* 13                             */
    RGB_MATRIX_CYCLE_UP_DOWN,              /* 14                             */
    RGB_MATRIX_CYCLE_OUT_IN,               /* 15                             */
    RGB_MATRIX_CYCLE_OUT_IN_DUAL,          /* 16                             */
    RGB_MATRIX_RAINBOW_MOVING_CHEVRON,     /* 17                             */
    RGB_MATRIX_CYCLE_PINWHEEL,             /* 18                             */
    RGB_MATRIX_CYCLE_SPIRAL,               /* 19                             */
    RGB_MATRIX_DUAL_BEACON,                /* 20                             */
    RGB_MATRIX_RAINBOW_BEACON,             /* 21                             */
    RGB_MATRIX_RAINBOW_PINWHEELS,          /* 22                             */
    RGB_MATRIX_RAINDROPS,                  /* 23                             */
    RGB_MATRIX_JELLYBEAN_RAINDROPS,        /* 24                             */
    RGB_MATRIX_HUE_BREATHING,              /* 25                             */
    RGB_MATRIX_HUE_PENDULUM,               /* 26                             */
    RGB_MATRIX_HUE_WAVE,                   /* 27                             */
    RGB_MATRIX_TYPING_HEATMAP,             /* 28                             */
    RGB_MATRIX_DIGITAL_RAIN,               /* 29                             */
    RGB_MATRIX_SOLID_REACTIVE_SIMPLE,      /* 30                             */
    RGB_MATRIX_SOLID_REACTIVE,             /* 31                             */
    RGB_MATRIX_SOLID_REACTIVE_WIDE,        /* 32                             */
    RGB_MATRIX_SOLID_REACTIVE_MULTIWIDE,   /* 33                             */
    RGB_MATRIX_SOLID_REACTIVE_CROSS,       /* 34                             */
    RGB_MATRIX_SOLID_REACTIVE_MULTICROSS,  /* 35                             */
    RGB_MATRIX_SOLID_REACTIVE_NEXUS,       /* 36                             */
    RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS,  /* 37                             */
    RGB_MATRIX_SPLASH,                     /* 38                             */
    RGB_MATRIX_MULTISPLASH,                /* 39                             */
    RGB_MATRIX_SOLID_SPLASH,               /* 40                             */
    RGB_MATRIX_SOLID_MULTISPLASH,          /* 41                             */
    RGB_MATRIX_PIXEL_RAIN,                 /* 42                             */
    RGB_MATRIX_PIXEL_FLOW,                 /* 43                             */
    RGB_MATRIX_PIXEL_FRACTAL,              /* 44                             */
};

#define OPENRGB_MAP_SIZE  (sizeof(openrgb_effect_map) / sizeof(openrgb_effect_map[0]))

/* ---- Helpers ---- */

/** Test whether a QMK keycode (uint16_t) fits in the 8-bit LED-name byte. */
static inline bool keycode_is_basic(uint16_t kc) {
    return (kc & 0xFF00) == 0;
}

/** Return a keycode suitable for LED keycap names (low byte, or KC_NO). */
static inline uint8_t keycode_name_byte(uint16_t kc) {
    return keycode_is_basic(kc) ? (uint8_t)(kc & 0xFF) : KC_NO;
}

/* ---- Protocol handlers (all write responses into data[]) ---- */

static void handle_get_protocol_version(uint8_t *data) {
    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_GET_PROTOCOL_VERSION;
    data[1] = OPENRGB_PROTOCOL_VERSION;
}

static void handle_get_qmk_version(uint8_t *data) {
    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_GET_QMK_VERSION;
    uint8_t pos = 1;
    for (uint8_t i = 0; pos < (OPENRGB_RAW_EPSIZE - 2) && QMK_VERSION[i]; i++) {
        data[pos++] = QMK_VERSION[i];
    }
}

static void handle_get_device_info(uint8_t *data) {
    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_GET_DEVICE_INFO;
    data[1] = RGB_MATRIX_LED_COUNT;
    data[2] = MATRIX_COLS * MATRIX_ROWS;

    uint8_t pos = 3;

    /* Product name */
    const char *product = PRODUCT;
    for (uint8_t i = 0; product[i] && pos < ((OPENRGB_RAW_EPSIZE - 2) / 2); i++) {
        data[pos++] = product[i];
    }
    data[pos++] = 0;

    /* Manufacturer */
    const char *vendor = MANUFACTURER;
    for (uint8_t i = 0; vendor[i] && pos < (OPENRGB_RAW_EPSIZE - 2); i++) {
        data[pos++] = vendor[i];
    }
}

static void handle_get_mode_info(uint8_t *data) {
    HSV hsv = rgb_matrix_get_hsv();
    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_GET_MODE_INFO;
    data[1] = rgb_matrix_get_mode();
    data[2] = rgb_matrix_get_speed();
    data[3] = hsv.h;
    data[4] = hsv.s;
    data[5] = hsv.v;
}

static void handle_get_led_info(uint8_t *data) {
    uint8_t first_led = data[1];
    uint8_t num_leds  = data[2];

    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_GET_LED_INFO;

    for (uint8_t i = 0; i < num_leds; i++) {
        uint8_t led = first_led + i;
        uint8_t di  = i * 7;

        if (led >= RGB_MATRIX_LED_COUNT) {
            data[di + 3] = OPENRGB_FAILURE;
        } else {
            data[di + 1] = g_led_config.point[led].x;
            data[di + 2] = g_led_config.point[led].y;
            data[di + 3] = g_led_config.flags[led];
            data[di + 4] = g_openrgb_direct_mode_colors[led].r;
            data[di + 5] = g_openrgb_direct_mode_colors[led].g;
            data[di + 6] = g_openrgb_direct_mode_colors[led].b;
        }

        /* Map LED to a keycode for OpenRGB keycap names */
        uint8_t row = 0, col = 0, found = 0;
        for (row = 0; row < MATRIX_ROWS; row++) {
            for (col = 0; col < MATRIX_COLS; col++) {
                if (g_led_config.matrix_co[row][col] == led) {
                    found = 1;
                    break;
                }
            }
            if (found) break;
        }

        if (!found || col >= MATRIX_COLS || row >= MATRIX_ROWS) {
            data[di + 7] = KC_NO;
        } else {
#if defined(DYNAMIC_KEYMAP_ENABLE)
            uint16_t kc = dynamic_keymap_get_keycode(0, row, col);
            data[di + 7] = keycode_name_byte(kc);
#else
            extern const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS];
            data[di + 7] = keycode_name_byte(pgm_read_word(&keymaps[0][row][col]));
#endif
        }
    }
}

static void handle_get_enabled_modes(uint8_t *data) {
    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_GET_ENABLED_MODES;
    uint8_t count = 0;
    /* Mode 0 is a placeholder; OpenRGB mode IDs start at 1 (DIRECT) */
    for (uint16_t m = 1; m < OPENRGB_MAP_SIZE && count < (OPENRGB_RAW_EPSIZE - 2); m++) {
        data[++count] = m;
    }
}

static void handle_set_mode(uint8_t *data) {
    uint8_t h     = data[1];
    uint8_t s     = data[2];
    uint8_t v     = data[3];
    uint8_t mode  = data[4];
    uint8_t speed = data[5];

    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_SET_MODE;

    if (mode >= OPENRGB_MAP_SIZE) {
        data[OPENRGB_RAW_EPSIZE - 2] = OPENRGB_FAILURE;
        return;
    }

    uint8_t qmk_mode = openrgb_effect_map[mode];
    if (qmk_mode >= RGB_MATRIX_EFFECT_MAX) {
        data[OPENRGB_RAW_EPSIZE - 2] = OPENRGB_FAILURE;
        return;
    }

    rgb_matrix_mode_noeeprom(qmk_mode);
    rgb_matrix_set_speed_noeeprom(speed);
    rgb_matrix_sethsv_noeeprom(h, s, v);

    /* mode 1 = OpenRGB direct mode → override all LEDs from our buffer */
    openrgb_direct_mode_active = (mode == 1);

    data[OPENRGB_RAW_EPSIZE - 2] = OPENRGB_SUCCESS;
}

static void handle_direct_set_single(uint8_t *data) {
    uint8_t led = data[1];
    uint8_t r   = data[2];
    uint8_t g   = data[3];
    uint8_t b   = data[4];

    data[0] = OPENRGB_MERGED_OFFSET + OPENRGB_DIRECT_MODE_SET_SINGLE;

    if (led >= RGB_MATRIX_LED_COUNT) {
        data[OPENRGB_RAW_EPSIZE - 2] = OPENRGB_FAILURE;
        return;
    }

    g_openrgb_direct_mode_colors[led].r = r;
    g_openrgb_direct_mode_colors[led].g = g;
    g_openrgb_direct_mode_colors[led].b = b;

    openrgb_direct_mode_active = true;
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);

    data[OPENRGB_RAW_EPSIZE - 2] = OPENRGB_SUCCESS;
}

static void handle_direct_set_many(uint8_t *data) {
    uint8_t first_led = data[1];
    uint8_t num_leds  = data[2];
    uint8_t max_led   = (uint8_t)((OPENRGB_RAW_EPSIZE - 3) / 3);   /* 9 with EPSIZE=32 */

    if (num_leds > max_led) {
        num_leds = max_led;
    }

    for (uint8_t i = 0; i < num_leds; i++) {
        uint8_t idx = first_led + i;
        if (idx >= RGB_MATRIX_LED_COUNT) {
            /* Bail — misaligned batch, the rest of the indices are also invalid */
            break;
        }
        uint8_t di = i * 3;
        g_openrgb_direct_mode_colors[idx].r = data[di + 3];
        g_openrgb_direct_mode_colors[idx].g = data[di + 4];
        g_openrgb_direct_mode_colors[idx].b = data[di + 5];
    }

    openrgb_direct_mode_active = true;
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
}

/* ---- Public API ---- */

bool openrgb_merged_handle(uint8_t *data, uint8_t length) {
    uint8_t cmd = data[0];

    /* Commands below the offset belong to VIA / Vial */
    if (!openrgb_is_offset_command(cmd)) {
        return false;
    }

    uint8_t base_cmd = cmd - OPENRGB_MERGED_OFFSET;

    /* Zero the response area (data itself) before filling */
    memset(data, 0x00, length);

    switch (base_cmd) {
        case OPENRGB_GET_PROTOCOL_VERSION:
            handle_get_protocol_version(data);
            break;
        case OPENRGB_GET_QMK_VERSION:
            handle_get_qmk_version(data);
            break;
        case OPENRGB_GET_DEVICE_INFO:
            handle_get_device_info(data);
            break;
        case OPENRGB_GET_MODE_INFO:
            handle_get_mode_info(data);
            break;
        case OPENRGB_GET_LED_INFO:
            handle_get_led_info(data);
            break;
        case OPENRGB_GET_ENABLED_MODES:
            handle_get_enabled_modes(data);
            break;
        case OPENRGB_SET_MODE:
            handle_set_mode(data);
            break;
        case OPENRGB_DIRECT_MODE_SET_SINGLE:
            handle_direct_set_single(data);
            break;
        case OPENRGB_DIRECT_MODE_SET_LEDS:
            handle_direct_set_many(data);
            /* Fire-and-forget — caller should NOT raw_hid_send() */
            return false;
        default:
            /* Not an OpenRGB command — let VIA try */
            return false;
    }

    /* Stamp end-of-message marker and signal caller to send */
    data[length - 1] = OPENRGB_END_OF_MESSAGE;
    return true;
}
