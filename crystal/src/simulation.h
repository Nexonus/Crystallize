#pragma once
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "patterns.h"

enum class CellState: uint8_t{
    Empty = 0,
    Replaceable = 1,
    Solid = 2
};
struct Grid{
    int height = 250;
    int width = 250;
    std::vector<CellState>state;
    std::vector<CrystalType>owner;
    std::vector<uint32_t>seedId;
};

struct Environment{
    float humidity = 0.75;
    float temperature = -12.0f;
    float pressure = 1.0f;
    float windAngle = 0.5f;
};

struct FrontierCell{
    int x;
    int y;
    int originX;
    int originY;
    CrystalType type;
    uint32_t seedId;
};

inline Grid grid;
inline Environment env;

inline std::vector<FrontierCell> frontier;
inline std::vector<int>crystalCells; // Cell indices for decay.

inline bool paused = false;
inline CrystalType activePattern = CrystalType::Cubic;

inline bool inBounds(int x, int y){
    return x>=0 && x < grid.width && y >= 0 && y < grid.height;
}
inline int cellIndex(int x, int y){
    return y * grid.width + x;
}

inline float seedBaseAngle(uint32_t seedId){
    uint32_t h = seedId * 2654435761u; // Mixing ID's by magic number
    float norm = static_cast<float>(h & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    return norm * 6.2831853f; // 2PI;
}

inline int countOccupiedNeighbors(int x, int y){
    int count = 0;
    for (int dy = -1; dy <= 1; ++dy){
        for (int dx = -1; dx <= 1; ++dx){
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            int ny = y + dy;
            if (!inBounds(nx, ny)) continue;

            CellState s = grid.state[cellIndex(nx, ny)];
            if (s == CellState::Replaceable || s == CellState::Solid){
                ++count;
            }
        }
    }
    return count;
}

inline void addNeighbors(int cx, int cy, int originX, int originY, float baseAngle, CrystalType type, uint32_t seedId){
    const int dirs[8][2] = {
        {1,0},{-1,0},{0,1},{0,-1},
        {1,1},{-1,1},{1,-1},{-1,-1} 
    }; // 8-directional padding.
    for (int i = 0; i<8; ++i){
        int nx = cx + dirs[i][0];
        int ny = cy + dirs[i][1];
        if (!inBounds(nx, ny)) continue;

        int nIdx = cellIndex(nx,ny);
        if(grid.state[nIdx] == CellState::Empty){
            frontier.push_back({nx,ny,originX,originY,baseAngle,type,seedId});
        }
    }
}

inline void spawnCrystalSeed(int gx, int gy, CrystalType type, uint32_t seedId){
    if (!inBounds(gx,gy)) return;
    int i = cellIndex(gx,gy);

    if (grid.state[i] == CellState::Empty){
        grid.state[i] = CellState::Replaceable;
        grid.owner[i] = CrystalType::Dendritic;
        grid.seedId[i] = seedId;
        crystalCells.push_back(i);
    }
    float baseAngle = seedBaseAngle(seedId);
    addNeighbors(gx,gy,gx,gy,baseAngle,CrystalType::Dendritic,seedId);
}

inline void crystalDecayStep(std::mt19937& rng, std::uniform_real_distribution<float>& dist){
    if (crystalCells.empty() || env.temperature <= 0.0f) return;
    float heatFactor = std::clamp(env.temperature / 10.0f, 0.05f, 1.5f);
    int decayChecks = std::min<int>(static_cast<int>(crystalCells.size()),
    static_cast<int>(50.0f * heatFactor) + 10);
}

inline void initSimulation(int w = 250, int h = 250){
    grid.width = w;
    grid.height = h;
    size_t total = static_cast<size_t>(w) * h;
    grid.state.assign(static_cast<size_t>(w) * h, CellState::Empty);
    grid.owner.assign(static_cast<size_t>(w) * h, CrystalType::Dendritic);
    grid.seedId.assign(total, 0);
    frontier.clear();
    crystalCells.clear();
}

inline void updateSimulation(double /*time*/){
    if (frontier.empty()) return;

    static std::mt19937 rng(42); // Generate pseudo-random number.
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    int steps = std::min<int>(static_cast<int>(frontier.size()) + 1, 250);

    for (int s = 0; s < steps && !frontier.empty(); ++s){
        size_t pick = static_cast<size_t>(dist(rng) * static_cast<float>(frontier.size()));
        if (pick >= frontier.size()) pick = frontier.size() - 1;
        FrontierCell cell = frontier[pick];
        frontier[pick] = frontier.back();
        frontier.pop_back();
        // We're taking one of the empty cells around the crystal.
        if (!inBounds(cell.x, cell.y)) continue;
        int id = cellIndex(cell.x, cell.y);
        if(grid.state[id] != CellState::Empty) continue;

        float dx = static_cast<float>(cell.x - cell.originX);
        float dy = static_cast<float>(cell.y - cell.originY);
        float theta = std::atan2(dy,dx);
        CrystalPattern pat = makePattern(cell.type);
        int neighbors = countOccupiedNeighbors(cell.x, cell.y);

        float shapeMultiplier = 1.0f;
        if (cell.type == CrystalType::Dendritic){
            float sixFold = 0.5f + 0.5f * std::cos(6.0f * theta); // six-fold symmetry
            float tipBoost = (neighbors <= 2) ? 1.35f : 0.45f;
            shapeMultiplier = (0.3f + 1.4f * sixFold) * tipBoost;
        }
        else if (cell.type == CrystalType::Cubic){
            float fourFold = std::fabs(std::cos(2.0f * theta));
            shapeMultiplier = 0.25f + 1.5f * fourFold;
        }
        else if (cell.type == CrystalType::Diamond){
            float diagFold = std::fabs(std::sin(2.0f * theta));
            float densityBoost = (neighbors >= 2 && neighbors <= 5) ? 1.3f : 0.7f;
            shapeMultiplier = (0.35f + 1.3f * diagFold) * densityBoost;
        }
        float prob = std::clamp(
            pat.attachProbability * shapeMultiplier * (0.5f + pat.branchBias * 0.5f),
            0.01f, 0.95f
        );
        if (dist(rng) < prob){
            grid.state[id] = (neighbors >= 3) ? CellState::Solid : CellState::Replaceable;
            grid.owner[id] = cell.type;
            grid.seedId[id] = cell.seedId;
            addNeighbors(cell.x, cell.y, cell.originX, cell.originY, cell.type, cell.seedId);
        }else{
            frontier.push_back(cell);
        }
    }
}