#include "patterns.h"

CrystalPattern makePattern(CrystalType t){
    switch(t){
        case CrystalType::Monocrystal:
        //sharpness, attachProb, kinkBoost, nucleationRate, nucleationTheta
            return{t, 4.0f, 0.35f, 3.0f, 0.0f, 0.0f};
        case CrystalType::Hopper:
            return{t, 4.0f, 0.35f, 0.4f, 0.0f, 0.0f};
        case CrystalType::Star:
            return{t, 4.0f, 0.35f, 1.0f, 0.02f, 0.785f};
    }
    return {t, 4.0f, 0.35f, 1.0f, 0.0f, 0.0f}; // Default
}