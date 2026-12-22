#pragma once
#include "imgui.h"
#include "train/gamemap.hpp"
#include "train/locomotive.hpp"

// Where to draw: `viewCentre` is the world point (mm) at the centre of the view, drawn at
// `pointsPerMm` points per mm (the camera's), screen y flipped. `displaySize` is in points.
struct DrawTarget {
    ImDrawList* drawList;
    train::Vec2 viewCentre;
    ImVec2 displaySize;
    float pixelsPerPoint;
    double pointsPerMm;
};

// Draws the layout in the "Model" style.
void drawTrack(const DrawTarget& target, const train::Layout& layout);

// Draws each switch's drive box and knob, over the track and under the locomotive.
void drawDriveBoxes(const DrawTarget& target, const train::Layout& layout);

// Draws the locomotive over the track, its rear bogie `bogieSpacing` behind the front one;
// draws nothing if the rear bogie is off the track.
void drawLocomotive(const DrawTarget& target, const train::Layout& layout,
                    const train::Locomotive& loco);
