#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>
#include <cassert>
#include <cmath>
#include <string_view>
using namespace aster;
using namespace aster::assets;

int main() {
    ExpressionEngine e(skin_classic,display_k151,track_idle,track_listening);
    const auto id = [&](uint64_t time) { return std::string_view(e.activeId(time)); };
    assert(e.submit({track_connecting,1,1,0},0));
    auto connect = e.frame(12,{1,1,1,1});
    assert(connect.icon == Icon::Spinner && connect.left.cx == 95);
    assert(std::abs(connect.left.height-77)<.01f && connect.right.height == 108);
    assert(!e.submit({track_happy,1,2,10},12));
    assert(e.submit({track_listening,1,3,12},12));
    assert(e.frame(12).icon == Icon::None);
    assert(!e.submit({track_happy,1,2,12},12));
    assert(e.submit({track_happy,1,4,20,.7f},20));
    auto smile = e.frame(180);
    assert(std::abs(smile.left.curvature-.7f)<.001f);
    assert(e.submit({track_speaking,1,5,180},180));
    assert(std::abs(e.frame(180).left.height-smile.left.height)<.001f);
    assert(id(400) == "happy");
    assert(e.frame(400,{0,0,0,1}).left.height > e.frame(400).left.height);
    assert(!e.submit({track_message,1,6,400},400));
    assert(e.submit({track_interrupt,2,1,410},410));
    assert(!e.submit({track_sad,1,999,410},410));
    assert(e.frame(410).left.curvature == 0 && e.frame(487).left.height < 30);
    assert(id(590) == "listening");
    assert(!e.submit({track_sad,2,2,200,1,300},590));
    assert(e.submit({track_sad,2,3,600,1,340},600));
    assert(id(939)=="sad" && id(940)=="listening");
    assert(e.frame(1100).left.sine == 0);
    assert(e.submit({track_curious,2,4,1100},1100));
    assert(e.submit({track_neutral,2,5,1120},1120));
    assert(id(1120) == "listening");
    assert(e.submit({track_setup_qr,2,6,1200},1200));
    assert(e.frame(1200).hidden);
    assert(!e.submit({track_dance,2,7,1200,1,500},1200));
    assert(e.submit({track_idle,3,1,1300},1300));
    assert(e.submit({track_done,3,2,1300},1300));
    assert(e.submit({track_nod,3,3,1400,1,800},1400));
    assert(!e.submit({track_message,3,4,1400},1400));
    assert(id(2300) == "idle"); // no resumed notification
    assert(e.submit({track_muted,3,5,2300},2300));
    assert(!e.submit({track_hello,3,6,2301},2301));
    assert(!e.submit({track_listening,3,7,2400},2301));
    assert(!e.submit({track_idle,3,8,0},100));
    assert(!e.submit({track_happy,4,1,2301},2301));
    assert(id(2301) == "muted");
    assert(e.submit({track_listening,4,1,2400},2400));
    assert(e.submit({track_shy,4,2,2400},2400));
    assert(id(10000000000ULL) == "listening");
    assert(e.frame(10000000000ULL).left.curvature == 0);
    assert(e.submit({track_dance,4,3,10000000000ULL},10000000000ULL));
    assert(id(10000010000ULL) == "dance");
    assert(!e.cancel(3,99,10000010000ULL));
    assert(e.cancel(4,4,10000010000ULL));
    assert(!e.cancel(4,4,10000010001ULL));
    assert(id(10000010001ULL) == "listening");
    assert(sample(track_connecting,800,skin_classic).left.rise > 1.8f);
    assert(sample(track_connecting,3780,skin_classic).left.close > .95f);
    for (auto ms : {3780,8380}) {
        assert(sample(track_muted,ms,skin_classic).left.close > .95f);
        assert(sample(track_muted,ms+250,skin_classic).right.close < .001f);
    }
    assert(track_muted.icon == Icon::Mic);
    assert(track_alarm.role == Role::Notification && track_alarm.icon == Icon::Alarm);
    assert(track_meeting.icon == Icon::Clock);
    assert(sample(track_interrupt,9999,skin_classic).left.close < .001f);
    assert(sample(track_proud,390,skin_classic).left.close > .83f);
    assert(sample(track_proud,390,skin_classic).right.close == 0);
}
