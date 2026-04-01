// ─────────────────────────────────────────────────────────────────────────────
// PATCH for textures.cpp
// Replace the existing init_palette() function (at the very bottom of the file)
// with this version. Everything above it (tex_palette[], textures[], shadow/water
// mask arrays) is identical to the original — do not change those.
// ─────────────────────────────────────────────────────────────────────────────

// Also ADD this include at the very top of textures.cpp, replacing:
//   #include <tice.h>
//   #include <graphx.h>
// with:
//   #include "nspire_compat.h"

// ── CHANGED: init_palette ─────────────────────────────────────────────────────
// Original wrote to the CE hardware palette register at 0xE30200.
// Now converts each xRGB1555 entry to RGB565 and stores in nspire_palette[].
void init_palette() {
    for(int i = 0; i < 256; i++) {
        nspire_palette[i] = xrgb1555_to_rgb565(tex_palette[i]);
    }
}
// ─────────────────────────────────────────────────────────────────────────────
