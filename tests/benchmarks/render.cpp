// Host-side CPU and traffic baseline, excluding panel I/O and audio tasks.
#include <aster/generated/Catalog.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <vector>

using namespace aster;
using namespace aster::assets;

namespace {
struct Sink {
    uint64_t pixels = 0;
    uint32_t hash = 0;
    static bool copy(void* context, Rect tile, const uint16_t* data) {
        auto& sink = *static_cast<Sink*>(context);
        const unsigned count = tile.width*tile.height;
        sink.pixels += count;
        // Read from each submitted tile, without simulating panel transfer.
        sink.hash = sink.hash*31u + data[count/2];
        return true;
    }
};

int run(bool partial, EyeBackend backend) {
    using Clock = std::chrono::steady_clock;
    auto caps = caps_k151;
    caps.partialRefresh = partial;
    Renderer renderer(display_k151,caps,backend);
    std::array<uint16_t,3200> scratch{};
    Sink sink;
    const Surface output{&sink,Sink::copy,scratch.data(),scratch.size()};
    std::vector<double> samples;
    samples.reserve(2100);
    uint64_t now = 0;
    for (auto track : tracks) {
        if (track->role == Role::Setup) continue;
        for (unsigned ms=0; ms<1000; ms+=20) {
            const auto start = Clock::now();
            const Pose pose = sample(*track,ms,skin_classic);
            auto frame = layoutFace(pose,skin_classic,display_k151.face,{0,0,0,.3f});
            frame.icon = track->icon;
            frame.phaseMs = ms;
            frame.iconColor = skin_classic.indicator;
            if (renderer.draw(frame,output,now,Mode::Expressive) != Result::Presented)
                return 1;
            const auto end = Clock::now();
            samples.push_back(std::chrono::duration<double,std::micro>(end-start).count());
            now += 20;
        }
    }
    std::sort(samples.begin(),samples.end());
    const auto count = samples.size();
    std::printf("%s %s frames=%zu p50_us=%.1f p95_us=%.1f p99_us=%.1f "
                "avg_bytes=%.0f checksum=%u\n",backend==EyeBackend::Sdf ? "SDF" : "Vector",partial ? "partial" : "full",
                count,samples[count/2],samples[count*95/100],samples[count*99/100],
                double(2*sink.pixels)/count,sink.hash);
    return 0;
}
} // namespace

int main() {
    for (auto backend : {EyeBackend::Vector,EyeBackend::Sdf})
        if (run(false,backend) || run(true,backend)) return 1;
    return 0;
}
