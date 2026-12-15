#pragma once
#include "imgui.h"
#include "train/gamemap.hpp"

// Draws the layout in the "Model" style. The view shows the centre of the GameMap;
// 1 mm = 1 pt, screen y flipped. `displaySize` is in points.
void drawTrack(ImDrawList* dl, const train::Layout& layout, train::Vec2 mapSize,
               ImVec2 displaySize, float pixelsPerPoint);
