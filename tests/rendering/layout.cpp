#include <aster/Layout.hpp>

constexpr auto k151 = aster::fitFace({36, 48, 248, 142});
static_assert(k151.x(-65) == 95 && k151.x(65) == 225 && k151.y(0) == 119);
constexpr auto circle = aster::fitFace({22, 63, 196, 114});
static_assert(circle.y(-71) >= 63 && circle.y(71) <= 177);
static_assert(circle.x(-124) == 22 && circle.x(124) == 218);
constexpr auto wide = aster::fitFace({0, 0, 320, 71});
static_assert(wide.scale == 0.5f && wide.center_x == 160);
int main() { return 0; }
