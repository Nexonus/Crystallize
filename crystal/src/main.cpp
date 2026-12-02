#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "simulation.h"
#include "patterns.h"
#include "rng.h"
#include "renderer.h"

struct Scenario { CrystalType type; float startConc; float evaporation; };

static Scenario scenarios[] = {
    {CrystalType::Monocrystal,   1.05f, 0.0f},
    {CrystalType::Hopper, 1.10f, 0.0005f},
    {CrystalType::Star,   1.10f, 0.0005f},
};

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "Crystallize", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load GLAD\n";
        return -1;
    }

    const int N = 250;
    Renderer renderer;
    renderer.init(N, N);

    RNG rng;
    Params params;
    Grid grid(N, N, 1.0f);
    CrystalPattern pattern;

    auto reset = [&](int i) {
        const Scenario& s = scenarios[i];
        grid = Grid(N, N, s.startConc);
        grid.seed(N / 2, N / 2, 3, 0.0f);
        pattern = makePattern(s.type);
        params.evaporation = s.evaporation;
    };
    reset(0);

    bool paused = false, spaceWas = false;
    const int stepsPerFrame = 2;

    while (!glfwWindowShouldClose(window)) {
        // Input (edge-detected so one key press = one action)
        bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (space && !spaceWas) paused = !paused;
        spaceWas = space;
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) reset(0);
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) reset(1);
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) reset(2);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)       // hold W: add water (dilute)
            for (auto& c : grid.cells)
                if (c.type == CellType::Liquid) c.concentration *= 0.995f;

        if (!paused)
            for (int i = 0; i < stepsPerFrame; i++) step(grid, pattern, params, rng);

        renderer.draw(grid);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}