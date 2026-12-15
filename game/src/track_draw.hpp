#pragma once
#include "imgui.h"
#include "train/gamemap.hpp"
#include "train/locomotive.hpp"

// Draws the layout in the "Model" style. The view shows the centre of the GameMap;
// 1 mm = 1 pt, screen y flipped. `displaySize` is in points.
void drawTrack(ImDrawList* dl, const train::Layout& layout, train::Vec2 mapSize,
               ImVec2 displaySize, float pixelsPerPoint);

// Draws the locomotive over the track, its rear bogie `bogieSpacing` behind the front one;
// draws nothing if the rear bogie is off the track.
void drawLocomotive(ImDrawList* dl, const train::Layout& layout, train::Vec2 mapSize,
                    ImVec2 displaySize, float pixelsPerPoint, const train::Locomotive& loco,
                    double bogieSpacing);
