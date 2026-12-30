#include "Preview.hpp"
#include "StudioCatalog.hpp"

namespace {
uint16_t pixels[studio::maxPixels];
uint8_t alpha[studio::maxPixels], text[studio::maxPixels];
aster::DisplayOptions options(unsigned flags) {
    aster::DisplayOptions style;
    style.signal = flags & 1;
    style.battery = flags & 2;
    style.caption = flags & 4;
    style.decorations = !(flags & 8);
    style.pixelSize = (flags >> 8) & 15;
    style.pixelGap = (flags >> 12) & 3;
    return style;
}
}

// One synchronous call produces one complete RGB565 image. Copy before the
// next call. Indices belong to the same immutable catalog as the HTML bundle.
extern "C" {
uint16_t* buffer() { return pixels; }

int renderFrame(unsigned scene, unsigned panel, unsigned skin, unsigned timeMs, unsigned flags) {
    if (scene > std::size(aster::assets::tracks) ||
        panel >= std::size(studio::panels) || skin >= std::size(studio::skins)) return -1;
    const auto* profile = aster::assets::findDisplay(studio::panels[panel]);
    const auto* palette = aster::assets::findSkin(studio::skins[skin]);
    if (!profile || !palette || profile->width*profile->height > int(studio::maxPixels)) return -1;
    const auto* track = scene == std::size(aster::assets::tracks)
                       ? nullptr : aster::assets::tracks[scene];
    const auto backend = (flags & 16) ? aster::EyeBackend::Sdf : aster::EyeBackend::Vector;
    return aster::preview::render(profile,palette,track,timeMs,pixels,options(flags),backend);
}

uint8_t* glyphs() { return text; }
uint8_t* coverage() { return alpha; }

int compose(unsigned index, unsigned flags, int width, int radius, unsigned rgb,
            int signal, int battery) {
    if (index>=std::size(studio::panels)) return 0;
    const auto* panel=aster::assets::findDisplay(studio::panels[index]);
    if (!panel) return 0;
    auto style=options(flags);
    style.borderWidth=width;
    style.cornerRadius=radius;
    style.borderColor=rgb;
    aster::Display display(*panel,style);
    return display.compose({0,0,panel->width,panel->height}, pixels, studio::maxPixels,
                           {signal,battery,text,sizeof(text)}, alpha);
}
}
