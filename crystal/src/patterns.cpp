#include "patterns.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
void loadPatterns(){
    fs::path dir(PATTERN_DIR);
    if (!fs::exists(dir)){
        std::cerr<<"Pattern directory not found: "<<dir<<"\n";
        return;
    }
    for (const auto& entry : fs::directory_iterator(dir)){
        if(entry.is_regular_file()){
            std::ifstream file(entry.path());
        }
    }
}