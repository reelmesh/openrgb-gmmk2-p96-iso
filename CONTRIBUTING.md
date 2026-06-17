# Contributing

## Origin of this code

**This project was created with substantial assistance from AI coding tools.**
The primary author is not a professional firmware or C++ developer. The code is
provided as a working reference and a starting point for anyone who wants to
turn it into a proper, upstream-quality contribution.

## What that means in practice

- Code style, comments, and structure may not follow OpenRGB or QMK conventions.
- Edge cases, error handling, and memory safety may be incomplete.
- The OpenRGB plugin uses **internal `ResourceManager` APIs** that can change
  between OpenRGB releases.
- The firmware patch modifies QMK/Vial behavior in a way that should be reviewed
  by someone familiar with those codebases before being submitted upstream.

## How you can help

If you are an experienced OpenRGB, QMK, or Vial developer and want to improve
this project:

1. **Review the firmware patch** in `firmware/` for correctness and safety.
2. **Replace the internal-API plugin** with a proper controller submitted to
   OpenRGB upstream, or at least re-implement the plugin using only public APIs
   if OpenRGB adds them.
3. **Test on other variants**: ANSI layout, GMMK2 65%, or other WB32-based
   GMMK2 boards.
4. **Improve documentation**: clearer instructions, better diagrams, or
   translations.

## Submitting changes

Pull requests are welcome. Please:

- Keep the AI-generated disclosure in place.
- Explain what you changed and why.
- Test that both the bridge and plugin still work after your change.

## License

All contributions must be compatible with the GNU General Public License v2
(GPL v2). See `LICENSE`.
