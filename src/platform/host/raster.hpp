// Rasterizador por software (PC): preenche um quadro 1280x720 ARGB a partir da lista de triangulos.
#pragma once
#include <algorithm>
#include <cmath>
#include "game.hpp"
namespace strike {
inline void rasterize(const DrawList& d, std::uint32_t* fb, int w = 1280, int h = 720) {
    for (std::size_t i = 0; i + 2 < d.size(); i += 3) {
        const Vertex* v[3] = {&d[i], &d[i + 1], &d[i + 2]};
        if (v[1]->y < v[0]->y) std::swap(v[0], v[1]);
        if (v[2]->y < v[0]->y) std::swap(v[0], v[2]);
        if (v[2]->y < v[1]->y) std::swap(v[1], v[2]);
        const int y0 = std::max(0, int(std::ceil(v[0]->y - .5f))), y1 = std::min(h, int(std::ceil(v[2]->y - .5f)));
        for (int y = y0; y < y1; ++y) {
            const float fy = y + .5f;
            auto at = [&](const Vertex* a, const Vertex* b) { return a->x + (b->x - a->x) * (fy - a->y) / (b->y - a->y); };
            float xa = at(v[0], v[2]), xb = fy < v[1]->y ? at(v[0], v[1]) : at(v[1], v[2]);
            if (xa > xb) std::swap(xa, xb);
            const int l = std::max(0, int(std::ceil(xa - .5f))), r = std::min(w, int(std::ceil(xb - .5f)));
            if (l < r) std::fill(fb + y * w + l, fb + y * w + r, v[0]->argb);
        }
    }
}
}
