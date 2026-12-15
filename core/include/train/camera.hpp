#pragma once
// The Camera: the player's view onto the GameMap, scrolled, never zoomed. 1 mm = 1 point.
// The position is the world point (mm, y up) at the centre of the view; `view` sizes are in
// points, which are the same numbers in mm at this fixed scale.
#include <string>

#include "train/geometry.hpp"

namespace train {

// Pan speeds, tuning values passed in as parameters.
struct CameraSettings {
    double keyPanSpeed = 1000;  // pt/s while a pan key is held, in every direction
    double wheelUnit = 40;      // pt of panning per wheel unit
};

struct PanKeys {
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
};

struct Camera {
    Vec2 centre;
};

// A camera with `target` at the view centre, clamped to the GameMap.
Camera makeCamera(Vec2 target, Vec2 map, Vec2 view);

// After the view size changed: the same world point stays at the centre, then clamps again.
void resizeView(Camera& camera, Vec2 map, Vec2 view);

// Held keys for `dt` seconds; diagonals are normalised, opposite keys cancel.
void panByKeys(Camera& camera, PanKeys keys, double dt, const CameraSettings& settings, Vec2 map,
               Vec2 view);

// A wheel / trackpad event in the OS's scroll direction (positive y = up, positive x = right).
// With `shift`, vertical motion becomes horizontal.
void panByWheel(Camera& camera, double dx, double dy, bool shift, const CameraSettings& settings,
                Vec2 map, Vec2 view);

// The state dump lines camera_x / camera_y (3 decimals), each ending in '\n'.
std::string describe(const Camera& camera);

}  // namespace train
