#pragma once
// Where a piece type's image goes in the world: the image is placed by its joint A.
#include "train/geometry.hpp"
#include "train/layout.hpp"

namespace train {

// A piece type's image: its size and where its joint A is, in pixels (y down), the heading joint
// A points out of the image (0..23, steps of 15 degrees, counter-clockwise as seen on screen;
// 12 = left), and its scale in pixels per mm.
struct PieceImage {
    Vec2 size;
    Vec2 jointA;
    int jointAHeading = 12;
    double pxPerMm = 1;
};

// The image's corners in world mm, named as in the image.
struct ImageCorners {
    Vec2 topLeft, topRight, bottomRight, bottomLeft;
};

// Places the image so its joint A lies on `a` (a placed piece's joint A), pointing the same way.
ImageCorners placeImage(const PieceImage& image, const JointPose& a);

}  // namespace train
