#pragma once
#include <cstdint>
// This is a base for the crystal growth (for ex. salt) simulation
// by default we'll use two states Liquid and Crystal which will
// be adequate to a null and solid state.
enum class CellType : uint8_t{
    Liquid,
    Crystal,
};

// Inspired by https://crystalverse.com/sodium-chloride-crystals/
struct Cell{
    CellType type = CellType::Liquid;
    float concentration = 0.0f;
    float defect = 0.0f; // The higher the density, the more opaque the crystal gets (so we increase alpha)
    // Otherwise we'll decrease it making 'perfect' crystal.
    uint16_t grain = 0; 
};

struct Grain{
    float theta;
};

