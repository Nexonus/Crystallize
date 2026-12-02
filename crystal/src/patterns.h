#pragma once
enum class CrystalType {Monocrystal, Hopper, Star};

struct CrystalPattern{
    CrystalType type;
    float sharpness;
    float attachProbability;
    float kinkBoost;
    float nucleationRate;
    float nucleationTheta;
};

CrystalPattern makePattern(CrystalType t);
