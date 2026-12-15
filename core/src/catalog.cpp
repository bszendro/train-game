#include "train/catalog.hpp"

#include <cmath>
#include <numbers>

namespace train {

namespace {

constexpr double kPi = std::numbers::pi;

PieceType straight(const char* id, double length) {
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi}, {{length, 0}, 0}};
    t.addPath(0, 1, Path::line({0, 0}, {length, 0}));
    t.states = {State{{1, 0}}};
    return t;
}

PieceType curve(const char* id, double radius, double degrees) {
    double sweep = degrees * kPi / 180.0;
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi},
                {{radius * std::sin(sweep), radius * (1 - std::cos(sweep))}, sweep}};
    t.addPath(0, 1, Path::arc({0, radius}, radius, -kPi / 2, sweep));
    t.states = {State{{1, 0}}};
    return t;
}

}  // namespace

Catalog fleischmannCatalog() {
    Catalog c;
    for (PieceType t : {straight("6101", 200), straight("6102", 105), straight("6103", 100),
                        curve("6120", 356.5, 36), curve("6122", 356.5, 18),
                        curve("6125", 420, 36), curve("6127", 420, 18)})
        c[t.id] = t;
    return c;
}

}  // namespace train
