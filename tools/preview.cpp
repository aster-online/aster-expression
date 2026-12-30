// Host-only renderer. Emit a binary PPM; Python adds the panel mask and labels.
#include "Preview.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace aster;
using namespace aster::assets;

int main(int argc, char** argv) {
    if (argc != 6 && !(argc == 7 && std::strcmp(argv[6],"--sdf")==0)) {
        std::fprintf(stderr,"Usage: aster-preview DISPLAY SKIN TRACK MS OUTPUT.ppm [--sdf]\n");
        return 1;
    }
    const auto* panel = findDisplay(argv[1]);
    const auto* skin = findSkin(argv[2]);
    const Track* track = nullptr;
    for (auto t : tracks) if (!std::strcmp(t->id,argv[3])) track=t;
    const bool demo = std::strcmp(argv[3],"dialogue")==0;
    if (!panel || !skin || (!demo && !track)) return 2;
    const uint64_t now = std::strtoull(argv[4],nullptr,10);
    std::vector<uint16_t> pixels(panel->width*panel->height);
    const auto backend = argc == 7 ? EyeBackend::Sdf : EyeBackend::Vector;
    if (preview::render(panel,skin,track,now,pixels.data(),{},backend) > 1) return 4;
    auto* out = std::fopen(argv[5],"wb");
    if (!out) return 5;
    std::fprintf(out,"P6\n%d %d\n255\n",panel->width,panel->height);
    for (uint16_t c : pixels) {
        std::fputc((c>>11)*255/31,out);
        std::fputc(((c>>5)&63)*255/63,out);
        std::fputc((c&31)*255/31,out);
    }
    return std::fclose(out) == 0 ? 0 : 6;
}
