#pragma once
#include <vector>

enum class CrystalType{
    Dendritic,
    Cubic,
    Diamond
};

struct CrystalPattern{
    CrystalType type;
    float branchBias; // More bias -> grow along the axis
    float attachProbability; // Needle like or dense mass
};

inline CrystalPattern makePattern(CrystalType type){
    switch(type){
        // Return a type, bias and attach prob.
        case CrystalType::Dendritic:
            return {type, 0.85f, 0.35f};
        case CrystalType::Cubic:
            return {type, 0.95f, 0.50f};
        case CrystalType::Diamond:
            return {type, 0.40f, 0.65f};
    }
    return {CrystalType::Dendritic, 0.85f, 0.35f}; // Default
}
void loadPatterns(); // Necessary to load patterns from cpp file.