#pragma once
#include <algorithm>
#include <cmath>
namespace MapGeometry {
constexpr double kMaxMercatorLatitude = 85.0511287798066;
constexpr double kPi = 3.14159265358979323846;
struct WorldPoint { double x = 0.0; double y = 0.0; };
struct Coordinate { double latitude = 0.0; double longitude = 0.0; };
inline bool isValidCoordinate(double lat, double lon) {
    return std::isfinite(lat) && std::isfinite(lon) && lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0;
}
inline int tileCount(int zoom) { return zoom >= 0 && zoom <= 22 ? (1 << zoom) : 0; }
inline WorldPoint toWorldPixels(double lat, double lon, int zoom) {
    const int count = tileCount(zoom);
    if (!count || !isValidCoordinate(lat, lon)) return {};
    const double clipped = std::clamp(lat, -kMaxMercatorLatitude, kMaxMercatorLatitude);
    const double world = 256.0 * count;
    const double s = std::sin(clipped * kPi / 180.0);
    return {(lon + 180.0) / 360.0 * world,
            (0.5 - std::log((1.0 + s) / (1.0 - s)) / (4.0 * kPi)) * world};
}
inline Coordinate fromWorldPixels(double x, double y, int zoom) {
    const int count = tileCount(zoom);
    if (!count || !std::isfinite(x) || !std::isfinite(y)) return {};
    const double world = 256.0 * count;
    const double ny = std::clamp(y / world, 0.0, 1.0);
    return {std::atan(std::sinh(kPi * (1.0 - 2.0 * ny))) * 180.0 / kPi,
            x / world * 360.0 - 180.0};
}
inline int tileX(double lon, int zoom) {
    const int count = tileCount(zoom);
    if (!count || !std::isfinite(lon)) return -1;
    return std::clamp(static_cast<int>(std::floor((std::clamp(lon, -180.0, 180.0) + 180.0) / 360.0 * count)), 0, count - 1);
}
inline int tileY(double lat, int zoom) {
    const int count = tileCount(zoom);
    if (!count || !std::isfinite(lat)) return -1;
    const double radians = std::clamp(lat, -kMaxMercatorLatitude, kMaxMercatorLatitude) * kPi / 180.0;
    const double value = (1.0 - std::asinh(std::tan(radians)) / kPi) / 2.0;
    return std::clamp(static_cast<int>(std::floor(value * count)), 0, count - 1);
}
} // namespace MapGeometry
