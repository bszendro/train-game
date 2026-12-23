#pragma once
#include <map>
#include <string>

#include "imgui.h"
#include "train/gamemap.hpp"
#include "train/locomotive.hpp"
#include "train/piece_image.hpp"

// Where to draw: `viewCentre` is the world point (mm) at the centre of the view, drawn at
// `pointsPerMm` points per mm (the camera's), screen y flipped. `displaySize` is in points.
struct DrawTarget {
    ImDrawList* drawList;
    train::Vec2 viewCentre;
    ImVec2 displaySize;
    float pixelsPerPoint;
    double pointsPerMm;
};

// A piece type drawn from an image: the image record, its loaded texture and whether it still
// wants the calibration overlay (true while its image is being lined up with the geometry).
struct TrackImage {
    train::PieceImage image;
    ImTextureID texture;
    bool calibrating;
};
using TrackImages = std::map<std::string, TrackImage>;  // by piece type id

// Draws the layout in the "Model" style. A placed piece whose type is in `images` is drawn from
// its image (after the ballast, before the sleepers) instead of procedural ballast, sleepers and
// rails; with `overlay`, thin procedural rails, the Body outline and joint ticks go over each
// such piece whose image is still `calibrating`.
void drawTrack(const DrawTarget& target, const train::Layout& layout,
               const TrackImages& images, bool overlay);

// Draws each switch's drive box and knob, over the track and under the locomotive.
void drawDriveBoxes(const DrawTarget& target, const train::Layout& layout);

// Draws the locomotive over the track, its rear bogie `bogieSpacing` behind the front one;
// draws nothing if the rear bogie is off the track.
void drawLocomotive(const DrawTarget& target, const train::Layout& layout,
                    const train::Locomotive& loco);
