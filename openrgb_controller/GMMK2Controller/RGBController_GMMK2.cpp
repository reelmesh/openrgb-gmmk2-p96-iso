/*********************************************************\\
| GMMK2 OpenRGB RGBController                             |
|                                                           |
| AI-generated with assistance. Provided as-is.             |
\\*********************************************************/

#include "RGBController_GMMK2.h"
#include <cstring>

/* 6 rows x 18 columns visual matrix for the main 100 key LEDs.
   0xFFFFFFFF marks empty cells. Generated from
   keyboards/gmmk/gmmk2/p96/iso/iso.c g_led_config.point coordinates. */
static const unsigned int MATRIX_MAP[] =
{
      0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,  16,  17,
     18,  19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,
     36,  37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,  50,  51,  52,  53,
     54,  55,  56,  57,  58,  59,  60,  61,  62,  63,  64,  65,  66, 0xFFFFFFFF,  67,  68,  69, 0xFFFFFFFF,
     70,  71,  72,  73,  74,  75,  76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87,
     88,  89,  90, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,  91, 0xFFFFFFFF, 0xFFFFFFFF,  92,  93,  94,  95,  96,  97,  98,  99, 0xFFFFFFFF
};

static const char* LED_NAMES[] =
{
    "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
    "Print", "Delete", "Insert", "Page Up", "Page Down",
    "`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "Backspace",
    "Num Lock", "Num /", "Num *", "Num -",
    "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "Enter",
    "Num 7", "Num 8", "Num 9", "Num +",
    "Caps Lock", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "#",
    "Num 4", "Num 5", "Num 6",
    "Shift L", "\\", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "Shift R", "Up", "Num 1", "Num 2", "Num 3", "Enter R",
    "Ctrl L", "Win L", "Alt L", "Space", "Alt R", "Fn", "Ctrl R", "Left", "Down", "Right", "Num 0", "Num .",
    "Side LED 1", "Side LED 2", "Side LED 3", "Side LED 4", "Side LED 5", "Side LED 6", "Side LED 7", "Side LED 8", "Side LED 9", "Side LED 10",
    "Side LED 11", "Side LED 12", "Side LED 13", "Side LED 14", "Side LED 15", "Side LED 16", "Side LED 17", "Side LED 18", "Side LED 19", "Side LED 20"
};

/* openrgb_mode_id, qmk_effect_value, name, has_speed, has_color */
static const struct { int id; int value; const char* name; bool has_speed; bool has_color; } MODE_TABLE[] =
{
    { 1,  1,  "Direct",            false, false },
    { 2,  1,  "Static",            false, true  },
    { 3,  2,  "Alphas Mods",       false, true  },
    { 4,  3,  "Gradient Up Down",  false, true  },
    { 5,  4,  "Gradient L-R",      false, true  },
    { 6,  5,  "Breathing",         true,  true  },
    { 7,  6,  "Band Sat",          true,  false },
    { 8,  7,  "Band Val",          true,  false },
    { 9,  8,  "Pinwheel Sat",      true,  false },
    { 10, 9,  "Pinwheel Val",      true,  false },
    { 11, 10, "Spiral Sat",        true,  false },
    { 12, 11, "Spiral Val",        true,  false },
    { 13, 12, "Cycle All",         true,  false },
    { 14, 13, "Cycle L-R",         true,  false },
    { 15, 14, "Cycle U-D",         true,  false },
    { 16, 15, "Cycle Out In",      true,  false },
    { 17, 16, "Cycle Out In Dual", true,  false },
    { 18, 17, "Rainbow Chevron",   true,  false },
    { 19, 18, "Cycle Pinwheel",    true,  false },
    { 20, 19, "Cycle Spiral",      true,  false },
    { 21, 20, "Dual Beacon",       true,  false },
    { 22, 21, "Rainbow Beacon",    true,  false },
    { 23, 22, "Rainbow Pinwheels", true,  false },
    { 24, 23, "Raindrops",         true,  true  },
    { 25, 24, "Jellybean Rain",    true,  true  },
    { 26, 25, "Hue Breathing",     true,  false },
    { 27, 26, "Hue Pendulum",      true,  false },
    { 28, 27, "Hue Wave",          true,  false },
    { 29, 28, "Typing Heatmap",    true,  true  },
    { 30, 29, "Digital Rain",      true,  true  },
    { 31, 30, "Reactive Simple",   true,  true  },
    { 32, 31, "Reactive",          true,  true  },
    { 33, 32, "Reactive Wide",     true,  true  },
    { 34, 33, "Reactive Multiwide",true,  true  },
    { 35, 34, "Reactive Cross",    true,  true  },
    { 36, 35, "Reactive Multicross",true, true  },
    { 37, 36, "Reactive Nexus",    true,  true  },
    { 38, 37, "Reactive Multinexus",true, true  },
    { 39, 38, "Splash",            true,  true  },
    { 40, 39, "Multisplash",       true,  true  },
    { 41, 40, "Solid Splash",      true,  true  },
    { 42, 41, "Solid Multisplash", true,  true  },
    { 43, 42, "Pixel Rain",        true,  true  },
    { 44, 43, "Pixel Flow",        true,  true  },
    { 45, 44, "Pixel Fractal",     true,  true  },
    { 46, 0,  "Off",               false, false },
    { 0,  0,  nullptr,             false, false }
};

RGBController_GMMK2::RGBController_GMMK2(GMMK2Controller* controller_ptr)
    : controller(controller_ptr)
{
    name        = "Glorious GMMK V2 96 ISO";
    vendor      = "Glorious";
    description = "OpenRGB offset-protocol controller (AI-generated)";
    version     = "0.9+offset";
    serial      = "";
    location    = "";
    type        = DEVICE_TYPE_KEYBOARD;
    flags       = CONTROLLER_FLAG_LOCAL;

    SetupZones();
    SetupModes();
}

RGBController_GMMK2::~RGBController_GMMK2()
{
    delete controller;
}

void RGBController_GMMK2::SetupZones()
{
    /* Clear existing zones */
    for(unsigned int i = 0; i < zones.size(); ++i)
    {
        delete zones[i].matrix_map;
    }
    zones.clear();
    leds.clear();

    /* Main Keys zone — MATRIX */
    zone main_zone;
    main_zone.name         = "Main Keys";
    main_zone.type         = ZONE_TYPE_MATRIX;
    main_zone.leds_min     = 100;
    main_zone.leds_max     = 100;
    main_zone.leds_count   = 100;
    main_zone.start_idx    = 0;
    main_zone.matrix_map   = new matrix_map_type;
    main_zone.matrix_map->height = 6;
    main_zone.matrix_map->width  = 18;
    main_zone.matrix_map->map    = new unsigned int[6 * 18];
    std::memcpy(main_zone.matrix_map->map, MATRIX_MAP, 6 * 18 * sizeof(unsigned int));
    zones.push_back(main_zone);

    /* Side LEDs zone — LINEAR */
    zone side_zone;
    side_zone.name         = "Side LEDs";
    side_zone.type         = ZONE_TYPE_LINEAR;
    side_zone.leds_min     = 20;
    side_zone.leds_max     = 20;
    side_zone.leds_count   = 20;
    side_zone.start_idx    = 100;
    side_zone.matrix_map   = nullptr;
    zones.push_back(side_zone);

    /* LEDs */
    for(int i = 0; i < 120; ++i)
    {
        led new_led;
        new_led.name  = LED_NAMES[i];
        new_led.value = i;
        leds.push_back(new_led);
    }

    SetupColors();
}

void RGBController_GMMK2::SetupModes()
{
    modes.clear();

    for(int i = 0; MODE_TABLE[i].name != nullptr; ++i)
    {
        mode new_mode;
        new_mode.name       = MODE_TABLE[i].name;
        new_mode.value      = MODE_TABLE[i].value;
        new_mode.flags      = 0;
        new_mode.speed_min  = 0;
        new_mode.speed_max  = 255;
        new_mode.brightness_min = 0;
        new_mode.brightness_max = 255;
        new_mode.colors_min = 0;
        new_mode.colors_max = 0;
        new_mode.speed      = 127;
        new_mode.brightness = 255;
        new_mode.direction  = MODE_DIRECTION_LEFT;
        new_mode.color_mode = MODE_COLORS_NONE;

        if(std::string(MODE_TABLE[i].name) == "Direct")
        {
            new_mode.flags      = MODE_FLAG_HAS_PER_LED_COLOR;
            new_mode.color_mode = MODE_COLORS_PER_LED;
        }
        else if(MODE_TABLE[i].has_color)
        {
            new_mode.flags      = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
            new_mode.colors_min = 1;
            new_mode.colors_max = 1;
            new_mode.color_mode = MODE_COLORS_MODE_SPECIFIC;
            new_mode.colors.push_back(ToRGBColor(255, 0, 0));
        }

        if(MODE_TABLE[i].has_speed)
        {
            new_mode.flags |= MODE_FLAG_HAS_SPEED;
        }

        modes.push_back(new_mode);
    }

    active_mode = 0; /* Direct */
}

void RGBController_GMMK2::ResizeZone(int /*zone*/, int /*new_size*/)
{
    /* Zones are fixed size */
}

void RGBController_GMMK2::SetCustomMode()
{
    active_mode = 0; /* Direct */
    if(controller)
    {
        controller->SetMode(1, 127, 0, 255, 255);
    }
}

void RGBController_GMMK2::DeviceUpdateMode()
{
    if(!controller)
    {
        return;
    }

    if(active_mode < 0 || active_mode >= static_cast<int>(modes.size()))
    {
        return;
    }

    const mode& m = modes[active_mode];

    uint8_t h = 0, s = 255, v = 255;
    if(m.colors.size() > 0)
    {
        RGBColor c = m.colors[0];
        h = RGBGetRValue(c);
        s = RGBGetGValue(c);
        v = RGBGetBValue(c);
    }

    controller->SetMode(static_cast<uint8_t>(m.value), static_cast<uint8_t>(m.speed), h, s, v);
}

void RGBController_GMMK2::DeviceSaveMode()
{
    /* Not implemented */
}

void RGBController_GMMK2::DeviceUpdateLEDs()
{
    UpdateZoneLEDs(0);
    UpdateZoneLEDs(1);
}

void RGBController_GMMK2::UpdateZoneLEDs(int zone_idx)
{
    if(!controller)
    {
        return;
    }

    if(zone_idx < 0 || zone_idx >= static_cast<int>(zones.size()))
    {
        return;
    }

    zone& z = zones[zone_idx];
    int start = z.start_idx;
    int count = z.leds_count;

    SendLEDRange(start, count);
}

void RGBController_GMMK2::UpdateSingleLED(int led)
{
    if(!controller)
    {
        return;
    }

    if(led < 0 || led >= static_cast<int>(colors.size()))
    {
        return;
    }

    RGBColor c = colors[led];
    controller->SetSingleLED(static_cast<uint8_t>(led),
                             static_cast<uint8_t>(RGBGetRValue(c)),
                             static_cast<uint8_t>(RGBGetGValue(c)),
                             static_cast<uint8_t>(RGBGetBValue(c)));
}

void RGBController_GMMK2::SendLEDRange(int start, int count)
{
    /* Pack RGB data. Max 9 LEDs per packet. */
    std::vector<uint8_t> rgb_data;
    rgb_data.reserve(count * 3);

    for(int i = 0; i < count; ++i)
    {
        RGBColor c = colors[start + i];
        rgb_data.push_back(static_cast<uint8_t>(RGBGetRValue(c)));
        rgb_data.push_back(static_cast<uint8_t>(RGBGetGValue(c)));
        rgb_data.push_back(static_cast<uint8_t>(RGBGetBValue(c)));
    }

    controller->SetLEDs(static_cast<uint8_t>(start), rgb_data);
}
