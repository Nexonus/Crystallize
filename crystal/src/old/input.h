#pragma once
#include <GLFW/glfw3.h>
#include "camera.h"
#include "patterns.h"
#include "simulation.h"

inline uint32_t nextSeedId = 1;

inline void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*unnamed mods here*/){
    if(button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS){
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        int winW=1, winH=1;

        glfwGetWindowSize(window, &winW, &winH);
        
        float u = static_cast<float>(xpos) / static_cast<float>(winW);
        float v = 1.0f - static_cast<float>(ypos) / static_cast<float>(winH);

        u = (u-0.5f)/camera.zoom + 0.5f - camera.panX;
        v = (v-0.5f)/camera.zoom + 0.5f - camera.panY;

        int gx = static_cast<int>(u*grid.width);
        int gy = static_cast<int>(v*grid.height);

        spawnCrystalSeed(gx, gy, activePattern, nextSeedId++);
    }
}

inline void keyCallback(GLFWwindow* window, int key, int /*scanmode*/, int action, int /*mods*/){
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_1) activePattern = CrystalType::Dendritic;
    else if (key == GLFW_KEY_2) activePattern = CrystalType::Cubic;
    else if (key == GLFW_KEY_3) activePattern = CrystalType::Diamond;
    else if (key == GLFW_KEY_SPACE) paused = !paused;
    else if (key == GLFW_KEY_R) {
            initSimulation(grid.width, grid.height);
            nextSeedId = 1;
    }
    else if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, true);
}

inline void initInput(GLFWwindow* window) {
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetKeyCallback(window, keyCallback);
}