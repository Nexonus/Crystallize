#pragma once
#include <vector>
#include <utility>
#include "cell.h"

class Grid{
    public:
        int height, width;
        std::vector<Cell> cells, next; // Next is our buffor/copy for next cell status.
        std::vector<Grain> grains;

        // Member initialization for width(width) etc.
        Grid(int height, int width, float initialConcentration) : height(height), width(width), cells(width * height), next(width * height){
            for (auto& c : cells) c.concentration = initialConcentration;
        }
        bool inBounds(int x, int y) const {return x >= 0 && y >= 0 && x < width && y < height;}
        Cell& at(int x, int y) {return cells[y * width + x];}
        const Cell& at (int x, int y) const {return cells[y * width + x];}

        bool isCrystal(int x, int y) const{
            return inBounds(x, y) && at(x,y).type == CellType::Crystal;
        }

        int addGrain(float theta) 
            {grains.push_back({theta});
            return (int)grains.size();
        }
        
        // cx, cy for center of the cell - half is the half width of the seed.
        void seed(int cx, int cy, int half, float theta){
            int id = addGrain(theta);
            for (int y = cy - half; y <= cy + half; y++)
                for (int x = cx - half; x <= cx + half; x++)
                    if (inBounds(x,y)){
                        Cell& c = at(x,y);
                        c.type = CellType::Crystal;
                        c.grain = id;
                        c.concentration = 0.0f;
                    }
        }
// So a vector of pairs (2-n tuples)
std::vector<std::pair<int,int>> boundaryLiquidCells() const {
        std::vector<std::pair<int,int>> out;
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++) {
                if (at(x, y).type != CellType::Liquid) continue;
                bool touches = false;
                for (int dy = -1; dy <= 1 && !touches; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        if ((dx || dy) && isCrystal(x + dx, y + dy)) { touches = true; break; }
                if (touches) out.push_back({x, y});
            }
        return out;
    }

std::vector<std::pair<int,int>> boundaryCrystalCells() const {
    std::vector<std::pair<int,int>> out;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            if (at(x, y).type != CellType::Crystal) continue;
            for (int k = 0; k < 4; k++) {
                int nx = x + dx[k], ny = y + dy[k];
                if (inBounds(nx, ny) && at(nx, ny).type == CellType::Liquid) {
                    out.push_back({x, y});
                    break;
                }
            }
        }
    return out;
}

float avgNeighborConcentration(int x, int y) const {
        const int dx[4] = {1, -1, 0, 0};
        const int dy[4] = {0, 0, 1, -1};
        float sum = 0.0f;
        int n = 0;
        for (int k = 0; k < 4; k++) {
            int nx = x + dx[k], ny = y + dy[k];
            if (inBounds(nx, ny) && at(nx, ny).type == CellType::Liquid) {
                sum += at(nx, ny).concentration;
                n++;
            }
        }
        return n ? sum / n : -1.0f;
    }
};