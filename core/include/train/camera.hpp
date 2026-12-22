#pragma once
// The Camera: the player's view onto the GameMap, scrolled, never zoomed, at a fixed scale of
// `pointsPerMm` window points per world mm (the game's is kPointsPerMm).
// The position is the world point (mm, y up) at the centre of the view; `view` sizes are in
// window points.
#include <string>

#include "train/geometry.hpp"

namespace train {

// The game's fixed scale: window points per world mm. The one place it is set.
inline constexpr double kPointsPerMm = 2;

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
    Vec2 centre;         // the clamped centre actually shown (and dumped)
    Vec2 wanted;         // the unclamped centre last chosen; a resize clamps this, not `centre`
    double pointsPerMm;  // window points per world mm
};

// A camera with `target` at the view centre, clamped to the GameMap, at `pointsPerMm`.
Camera makeCamera(Vec2 target, Vec2 map, Vec2 view, double pointsPerMm);

// After the view size changed: the same world point stays at the centre, then clamps again.
// Safe to call every frame; growing the view past the GameMap and shrinking back restores the
// original centre. A pan takes the shown centre as the new wanted one.
void resizeView(Camera& camera, Vec2 map, Vec2 view);

// Held keys for `dt` seconds; diagonals are normalised, opposite keys cancel.
void panByKeys(Camera& camera, PanKeys keys, double dt, const CameraSettings& settings, Vec2 map,
               Vec2 view);

// A wheel / trackpad event in the OS's scroll direction (positive y = up, positive x = right).
// With `shift`, vertical motion becomes horizontal, but only when there is no horizontal motion.
void panByWheel(Camera& camera, double dx, double dy, bool shift, const CameraSettings& settings,
                Vec2 map, Vec2 view);

// The world point shown at window point `point` (points from the top left, y down).
Vec2 screenToWorld(const Camera& camera, Vec2 point, Vec2 view);

// The state dump lines camera_x / camera_y / points_per_mm (3 decimals), each ending in '\n'.
std::string describe(const Camera& camera);

}  // namespace train
