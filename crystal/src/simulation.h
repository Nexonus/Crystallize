#pragma once
#include <cmath>
#include "grid.h"
#include <algorithm>
#include "patterns.h"
#include "rng.h"

struct Params{
    float diffusion = 0.2f;
    float saturation = 1.0f;
    float evaporation = 0.001f;
    float growthRate = 0.5f;
    float dissolveRate = 0.05f;
    float defectThreshold = 1.15f;
    float defectGain = 4.0f;
    float crystalDensity = 0.3f;
};

struct Attach {float weight = 0.0f; int grain = 0;};

inline Attach attachWeight(const Grid& g, int x, int y, const CrystalPattern& p){
    Attach best;
    int crystalNeighbors = 0;

    int axial = 0;
    for (int dy= -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++){
            if (!dx && !dy) continue;
            if (!g.isCrystal(x + dx, y + dy)) continue;
            if (dx == 0 || dy == 0) axial++;

            const Cell& n = g.at(x + dx, y + dy);
            float theta = g.grains[n.grain - 1].theta;
            float angle = std::atan2((float)-dy, (float)-dx);
            float align = 0.5f * (1.0f + std::cos(4.0f * (angle - theta)));
            float w = std::pow(align, p.sharpness);
            if (w > best.weight) {best.weight = w; best.grain = n.grain;}
    }
    best.weight *= std::pow(p.kinkBoost, (float)(axial - 1));
    return best;
}

inline void diffuse(Grid& g, float D){
    if (D <= 0.0f) return;
    g.next = g.cells;
    const int dx[4] = {1,-1,0,0};
    const int dy[4] = {0,0,1,-1};
    for (int y=0; y < g.height; y++)
        for (int x = 0; x < g.width; x++){
            const Cell& c = g.cells[y * g.width + x];
            if (c.type != CellType::Liquid) continue;
            float delta = 0.0f;
            for (int k = 0; k < 4; k++){
                int nx = x + dx[k], ny = y + dy[k];
                if (!g.inBounds(nx,ny)) continue;
                const Cell& n = g.at(nx,ny);
                if (n.type == CellType::Liquid) delta += D * (n.concentration - c.concentration);
            }
        g.next[y * g.width + x].concentration += delta;
    }
    std::swap(g.cells, g.next);
}

inline void consume(Grid& g, int x, int y, float amount) {
    const int dx[4] = {1,-1,0,0}, dy[4] = {0,0,1,-1};
    int nx[4], ny[4], n = 0;
    for (int k = 0; k < 4; k++) {
        int px = x + dx[k], py = y + dy[k];
        if (g.inBounds(px, py) && g.at(px, py).type == CellType::Liquid) { nx[n] = px; ny[n] = py; n++; }
    }
    for (int i = 0; i < n; i++) {
        Cell& c = g.at(nx[i], ny[i]);
        c.concentration = std::max(0.f, c.concentration - amount / n);
    }
}

inline void step(Grid& g, const CrystalPattern& p, const Params& params, RNG& rng) {
    // Evaporation
    for (auto& c : g.cells)
        if (c.type == CellType::Liquid) c.concentration += params.evaporation;

    // Diffusion
    diffuse(g, params.diffusion);

    // Growth
    for (auto [x, y] : g.boundaryLiquidCells()) {
        Cell& c = g.at(x, y);
        float S = c.concentration / params.saturation;
        if (S <= 1.0f) continue;

        Attach a = attachWeight(g, x, y, p);
        if (a.grain == 0) continue;

        float probAttach = p.attachProbability * (S - 1.0f) * params.growthRate * a.weight;
        if (!rng.chance(probAttach)) continue;

        c.type = CellType::Crystal;
        //consume(g, x, y, params.crystalDensity);
        c.grain = a.grain;
        c.defect = std::clamp((S - params.defectThreshold) * params.defectGain, 0.0f, 1.0f);
        c.concentration = 0.0f;

        if (p.nucleationRate > 0.f && rng.chance(p.nucleationRate * (S - 1.0f))) {
            float parent = g.grains[a.grain - 1].theta;
            c.grain = g.addGrain(parent + p.nucleationTheta);
        }
    }

    // Dissolution
    for (auto [x, y] : g.boundaryCrystalCells()) {
        float avg = g.avgNeighborConcentration(x, y);
        if (avg < 0.f) continue;
        float S = avg / params.saturation;
        if (S < 1.0f && rng.chance((1.0f - S) * params.dissolveRate)) {
            Cell& c = g.at(x, y);
            c.type = CellType::Liquid;
            c.concentration = params.saturation;
            c.defect = 0.0f;
            c.grain = 0;
        }
    }
}