#pragma once
#include "imgui.h"
#include "train/gamemap.hpp"
#include "train/locomotive.hpp"

// Draws the layout in the "Model" style. `viewCentre` is the world point (mm) at the centre of
// the view; 1 mm = 1 pt, screen y flipped. `displaySize` is in points.
void drawTrack(ImDrawList* dl, const train::Layout& layout, train::Vec2 viewCentre,
               ImVec2 displaySize, float pixelsPerPoint);

// Draws each switch's drive box and knob, over the track and under the locomotive.
void drawDriveBoxes(ImDrawList* dl, const train::Layout& layout, train::Vec2 viewCentre,
                    ImVec2 displaySize, float pixelsPerPoint);

// Draws the locomotive over the track, its rear bogie `bogieSpacing` behind the front one;
// draws nothing if the rear bogie is off the track.
void drawLocomotive(ImDrawList* dl, const train::Layout& layout, train::Vec2 viewCentre,
                    ImVec2 displaySize, float pixelsPerPoint, const train::Locomotive& loco,
                    double bogieSpacing);
