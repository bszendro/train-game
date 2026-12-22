#include <catch2/catch_test_macros.hpp>

#include <cmath>

#include "tolerance.hpp"
#include "train/camera.hpp"

using namespace train;
using namespace train::testing;

namespace {
const Vec2 kMap{2000, 1000};
const Vec2 kView{400, 300};
// Test parameters, not the game's tuning values.
const CameraSettings kSettings{100, 10};
}  // namespace

TEST_CASE("a camera centres on the target when it fits") {
    requireNear(makeCamera({800, 600}, kMap, kView, 1).centre, {800, 600});
}

TEST_CASE("the view never shows anything outside the GameMap") {
    requireNear(makeCamera({10, 10}, kMap, kView, 1).centre, {200, 150});
    requireNear(makeCamera({1990, 990}, kMap, kView, 1).centre, {1800, 850});
    requireNear(makeCamera({-50, 5000}, kMap, kView, 1).centre, {200, 850});
}

TEST_CASE("an axis where the GameMap is smaller than the view stays centred") {
    // x: map 300 < view 400; y scrolls normally.
    Camera c = makeCamera({10, 600}, {300, 1000}, kView, 1);
    requireNear(c.centre, {150, 600});
    panByKeys(c, {.left = true}, 1.0, kSettings, {300, 1000}, kView);
    panByKeys(c, {.up = true}, 1.0, kSettings, {300, 1000}, kView);
    requireNear(c.centre, {150, 700});
}

TEST_CASE("a view exactly as large as the GameMap does not scroll") {
    Camera c = makeCamera({0, 0}, {400, 300}, kView, 1);
    requireNear(c.centre, {200, 150});
}

TEST_CASE("resizing keeps the world point at the centre") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    resizeView(c, kMap, {800, 500});
    requireNear(c.centre, {800, 600});
}

TEST_CASE("resizing clamps again when the larger view crosses an edge") {
    Camera c = makeCamera({250, 600}, kMap, kView, 1);
    resizeView(c, kMap, {800, 500});
    requireNear(c.centre, {400, 600});
}

TEST_CASE("resizing past the GameMap size centres that axis") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    resizeView(c, kMap, {400, 1500});
    requireNear(c.centre, {800, 500});
}

TEST_CASE("a held key pans at the key speed, y up") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    panByKeys(c, {.right = true}, 0.5, kSettings, kMap, kView);
    requireNear(c.centre, {850, 600});
    panByKeys(c, {.up = true}, 0.5, kSettings, kMap, kView);
    requireNear(c.centre, {850, 650});
    panByKeys(c, {.left = true}, 1.0, kSettings, kMap, kView);
    requireNear(c.centre, {750, 650});
    panByKeys(c, {.down = true}, 1.0, kSettings, kMap, kView);
    requireNear(c.centre, {750, 550});
}

TEST_CASE("diagonal panning is normalised to the key speed") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    panByKeys(c, {.right = true, .up = true}, 1.0, kSettings, kMap, kView);
    const double d = 100 / std::sqrt(2.0);
    requireNear(c.centre, {800 + d, 600 + d});
}

TEST_CASE("opposite keys cancel and no key does not move") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    panByKeys(c, {.left = true, .right = true}, 1.0, kSettings, kMap, kView);
    panByKeys(c, {}, 1.0, kSettings, kMap, kView);
    requireNear(c.centre, {800, 600});
}

TEST_CASE("key panning stops at the edge") {
    Camera c = makeCamera({1790, 600}, kMap, kView, 1);
    panByKeys(c, {.right = true}, 1.0, kSettings, kMap, kView);
    requireNear(c.centre, {1800, 600});
}

TEST_CASE("the wheel pans wheelUnit per unit, fractions included") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    panByWheel(c, 0, 1, false, kSettings, kMap, kView);
    requireNear(c.centre, {800, 610});
    panByWheel(c, -0.5, -2.5, false, kSettings, kMap, kView);
    requireNear(c.centre, {795, 585});
}

TEST_CASE("shift turns vertical wheel motion into horizontal panning") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    panByWheel(c, 0, 2, true, kSettings, kMap, kView);
    requireNear(c.centre, {780, 600});  // wheel up = towards the left, like y up = towards the top
    panByWheel(c, 0, -1, true, kSettings, kMap, kView);
    requireNear(c.centre, {790, 600});
}

TEST_CASE("wheel panning stops at the edge") {
    Camera c = makeCamera({800, 840}, kMap, kView, 1);
    panByWheel(c, 0, 5, false, kSettings, kMap, kView);
    requireNear(c.centre, {800, 850});
}

TEST_CASE("describe gives camera_x and camera_y with 3 decimals, and points_per_mm") {
    Camera c{{1.5, -2.25}, {1.5, -2.25}, 2};
    REQUIRE(describe(c) == "camera_x=1.500\ncamera_y=-2.250\npoints_per_mm=2.000\n");
}

TEST_CASE("growing the view past the GameMap and shrinking it back keeps the original centre") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    resizeView(c, kMap, {2500, 1500});
    requireNear(c.centre, {1000, 500});  // centred while the GameMap is smaller than the view
    resizeView(c, kMap, {2500, 1500});   // calling again every frame changes nothing
    resizeView(c, kMap, kView);
    requireNear(c.centre, {800, 600});
}

TEST_CASE("panning after a resize continues from the centre shown") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    resizeView(c, kMap, {2500, 1500});
    PanKeys right;
    right.right = true;
    panByKeys(c, right, 1.0, kSettings, kMap, {2500, 1500});
    resizeView(c, kMap, kView);
    requireNear(c.centre, {1000, 500});  // a real pan took the shown centre as the new desire
}

TEST_CASE("shift keeps native horizontal motion and converts vertical only when there is none") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    panByWheel(c, 3, 3, true, kSettings, kMap, kView);
    requireNear(c.centre, {830, 600});
    panByWheel(c, -1, 5, true, kSettings, kMap, kView);
    requireNear(c.centre, {820, 600});
}

TEST_CASE("a no-key pan while the view is small does not lose the centre for a later regrow") {
    Camera c = makeCamera({800, 600}, kMap, kView, 1);
    resizeView(c, kMap, {2500, 1500});
    panByKeys(c, {}, 1.0, kSettings, kMap, {2500, 1500});  // main calls this every frame
    resizeView(c, kMap, kView);
    requireNear(c.centre, {800, 600});
}

TEST_CASE("a window point maps to the world point shown there, screen y flipped") {
    const Camera camera{{500, 300}, {500, 300}, 1};
    requireNear(screenToWorld(camera, {400, 300}, {800, 600}), {500, 300});
    requireNear(screenToWorld(camera, {0, 0}, {800, 600}), {100, 600});
    requireNear(screenToWorld(camera, {800, 600}, {800, 600}), {900, 0});
}

TEST_CASE("at 2 pt per mm the view shows half as many mm, so the clamp margins halve") {
    // A 400 x 300 pt view shows 200 x 150 mm.
    requireNear(makeCamera({10, 10}, kMap, kView, 2).centre, {100, 75});
    requireNear(makeCamera({1990, 990}, kMap, kView, 2).centre, {1900, 925});
    // x: map 300 mm > 200 mm shown, so it scrolls instead of centring.
    requireNear(makeCamera({10, 600}, {300, 1000}, kView, 2).centre, {100, 600});
}

TEST_CASE("at 2 pt per mm a key pan moves the key speed in points, half that in mm") {
    Camera c = makeCamera({800, 600}, kMap, kView, 2);
    panByKeys(c, {.right = true}, 1.0, kSettings, kMap, kView);
    requireNear(c.centre, {850, 600});
}

TEST_CASE("at 2 pt per mm a wheel unit pans wheelUnit points, half that in mm") {
    Camera c = makeCamera({800, 600}, kMap, kView, 2);
    panByWheel(c, 0, 1, false, kSettings, kMap, kView);
    requireNear(c.centre, {800, 605});
}

TEST_CASE("at 2 pt per mm a window point is half its offset from the view centre away in mm") {
    const Camera camera{{500, 300}, {500, 300}, 2};
    requireNear(screenToWorld(camera, {400, 300}, {800, 600}), {500, 300});
    requireNear(screenToWorld(camera, {0, 0}, {800, 600}), {300, 450});
    requireNear(screenToWorld(camera, {800, 600}, {800, 600}), {700, 150});
}
