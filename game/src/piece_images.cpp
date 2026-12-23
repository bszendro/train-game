#include "piece_images.hpp"

#include <cstdint>
#include <cstdio>

namespace {

// A piece type's image file, beside the executable, and its hand-measured record (spec
// png-track-pieces, decision 3): image size, joint A's pixel, the heading it points out of the
// image (12 = left) and the scale, 2123 px between the rail ends for 250 mm. `calibrating` gives
// the image the calibration overlay while it is being lined up; G250's is done (ticket 03).
struct PieceImageFile {
    const char* type;
    const char* file;
    train::PieceImage image;
    bool calibrating;
};
const PieceImageFile kPieceImageFiles[] = {
    {"G250", "assets/track/G250.png", {{2241, 415}, {58.5, 199}, 12, 2123.0 / 250.0}, false},
};

ImTextureID toTextureId(SDL_Texture* texture) {
    return ImTextureID(reinterpret_cast<std::intptr_t>(texture));
}

SDL_Texture* toTexture(ImTextureID id) {
    return reinterpret_cast<SDL_Texture*>(static_cast<std::intptr_t>(id));
}

}  // namespace

PieceImages::PieceImages(SDL_Renderer* renderer, const std::string& base) {
    for (const PieceImageFile& f : kPieceImageFiles) {
        const std::string path = base + f.file;
        SDL_Surface* surface = SDL_LoadPNG(path.c_str());
        SDL_Texture* texture = surface ? SDL_CreateTextureFromSurface(renderer, surface) : nullptr;
        if (surface) SDL_DestroySurface(surface);
        if (!texture) {
            std::fprintf(stderr, "warning: piece image '%s': %s; %s is drawn procedurally\n",
                         path.c_str(), SDL_GetError(), f.type);
            continue;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
        images_[f.type] = {f.image, toTextureId(texture), f.calibrating};
    }
}

PieceImages::~PieceImages() {
    for (const auto& [type, image] : images_) SDL_DestroyTexture(toTexture(image.texture));
}

std::string PieceImages::types() const {
    std::string out;
    for (const auto& [type, image] : images_) out += (out.empty() ? "" : ",") + type;
    return out.empty() ? "none" : out;
}
