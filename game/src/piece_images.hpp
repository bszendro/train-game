#pragma once
#include <SDL3/SDL.h>

#include <string>

#include "track_draw.hpp"

// The piece types drawn from an image, each image loaded into a texture from its file beside the
// executable. Owns the textures: destroy it before the renderer. A file that is missing or won't
// load prints a warning and its piece type stays procedural.
class PieceImages {
public:
    // `base` is the executable's directory, ending in a separator.
    PieceImages(SDL_Renderer* renderer, const std::string& base);
    ~PieceImages();
    PieceImages(const PieceImages&) = delete;
    PieceImages& operator=(const PieceImages&) = delete;

    const TrackImages& images() const { return images_; }
    // The piece types drawn from an image, comma-separated, or "none" (for the state dump).
    std::string types() const;

private:
    TrackImages images_;
};
