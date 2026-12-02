#pragma once
#include <random>

struct RNG{
    std::mt19937 gen{12345};
    bool chance(float p){return std::uniform_real_distribution<float>(0.0f, 1.0f)(gen) < p;}
};