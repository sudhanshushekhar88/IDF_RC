#include "MapGeometry.h"

#include <cmath>
#include <iostream>

namespace {
bool expect(bool condition, const char *message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
}

int main() {
    bool ok = true;
    ok &= expect(MapGeometry::isValidCoordinate(0.0, 0.0), "origin is valid");
    ok &= expect(MapGeometry::isValidCoordinate(90.0, 180.0), "upper coordinate bounds are valid");
    ok &= expect(!MapGeometry::isValidCoordinate(90.01, 0.0), "latitude outside bounds is rejected");
    ok &= expect(!MapGeometry::isValidCoordinate(0.0, 180.01), "longitude outside bounds is rejected");
    ok &= expect(MapGeometry::tileCount(0) == 1, "zoom zero has one tile");
    ok &= expect(MapGeometry::tileCount(2) == 4, "zoom two has four tiles per axis");
    ok &= expect(MapGeometry::tileCount(-1) == 0, "negative zoom is rejected");
    ok &= expect(MapGeometry::tileCount(23) == 0, "zoom above supported maximum is rejected");

    const auto origin = MapGeometry::toWorldPixels(0.0, 0.0, 2);
    ok &= expect(std::abs(origin.x - 512.0) < 1e-9, "origin maps to world pixel x=512 at zoom two");
    ok &= expect(std::abs(origin.y - 512.0) < 1e-9, "origin maps to world pixel y=512 at zoom two");
    ok &= expect(MapGeometry::tileX(0.0, 2) == 2, "origin maps to XYZ tile x=2 at zoom two");
    ok &= expect(MapGeometry::tileY(0.0, 2) == 2, "origin maps to XYZ tile y=2 at zoom two");

    constexpr double latitude = 30.3165;
    constexpr double longitude = 78.0322;
    const auto world = MapGeometry::toWorldPixels(latitude, longitude, 14);
    const auto roundTrip = MapGeometry::fromWorldPixels(world.x, world.y, 14);
    ok &= expect(std::abs(roundTrip.latitude - latitude) < 1e-6, "latitude survives Web Mercator round trip");
    ok &= expect(std::abs(roundTrip.longitude - longitude) < 1e-6, "longitude survives Web Mercator round trip");

    const auto northPole = MapGeometry::toWorldPixels(90.0, 0.0, 4);
    const auto northEdge = MapGeometry::toWorldPixels(MapGeometry::kMaxMercatorLatitude, 0.0, 4);
    ok &= expect(std::abs(northPole.y - northEdge.y) < 1e-6, "polar coordinates clamp to Web Mercator latitude limit");

    if (!ok) return 1;
    std::cout << "All map geometry tests passed.\n";
    return 0;
}
