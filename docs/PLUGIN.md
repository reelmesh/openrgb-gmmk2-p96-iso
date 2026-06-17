> **⚠️ AI-generated guide** — written with AI assistance.

# OpenRGB Drop-in Plugin (Experimental / Non-working)

The files in `plugin_experimental/` were an attempt to make a drop-in `.so`
plugin that runs inside OpenRGB and registers the GMMK2 as a native device.

## Why it does not work

OpenRGB does **not** export the `RGBController` C++ class symbols from its
binary. When the plugin tries to subclass `RGBController`, OpenRGB fails to load
it with:

```text
undefined symbol: _ZTI13RGBController
```

Because of this, the only supported way to add a new device is to compile the
controller directly into OpenRGB.

## What to use instead

See [`CONTROLLER.md`](CONTROLLER.md) for the working compiled-controller
approach.

## Keeping the experimental files

The `plugin_experimental/` directory is kept as a reference and starting point
in case OpenRGB ever exposes controller symbols to plugins or adds a public
factory API. It is not recommended for daily use.
