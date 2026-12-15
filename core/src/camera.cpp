#include "train/camera.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace train {

namespace {

// One axis: centred when the GameMap is no larger than the view, else kept inside it.
double clampAxis(double c, double map, double view) {
    if (map <= view) return map * 0.5;
    return std::clamp(c, view * 0.5, map - view * 0.5);
}

void clampCamera(Camera& camera, Vec2 map, Vec2 view) {
    camera.centre.x = clampAxis(camera.centre.x, map.x, view.x);
    camera.centre.y = clampAxis(camera.centre.y, map.y, view.y);
}

}  // namespace

Camera makeCamera(Vec2 target, Vec2 map, Vec2 view) {
    Camera camera{target};
    clampCamera(camera, map, view);
    return camera;
}

void resizeView(Camera& camera, Vec2 map, Vec2 view) { clampCamera(camera, map, view); }

void panByKeys(Camera& camera, PanKeys keys, double dt, const CameraSettings& settings, Vec2 map,
               Vec2 view) {
    double dx = (keys.right ? 1 : 0) - (keys.left ? 1 : 0);
    double dy = (keys.up ? 1 : 0) - (keys.down ? 1 : 0);
    if (dx != 0 && dy != 0) {
        dx /= std::sqrt(2.0);
        dy /= std::sqrt(2.0);
    }
    camera.centre.x += dx * settings.keyPanSpeed * dt;
    camera.centre.y += dy * settings.keyPanSpeed * dt;
    clampCamera(camera, map, view);
}

void panByWheel(Camera& camera, double dx, double dy, bool shift, const CameraSettings& settings,
                Vec2 map, Vec2 view) {
    if (shift) {
        dx -= dy;  // wheel up moves the view left, as it moves it up without Shift
        dy = 0;
    }
    camera.centre.x += dx * settings.wheelUnit;
    camera.centre.y += dy * settings.wheelUnit;
    clampCamera(camera, map, view);
}

std::string describe(const Camera& camera) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "camera_x=%.3f\ncamera_y=%.3f\n", camera.centre.x,
                  camera.centre.y);
    return buf;
}

}  // namespace train
