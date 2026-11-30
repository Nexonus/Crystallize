#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <string>
#include <cmath>

#ifndef PATTERN_DIR
#define PATTERN_DIR "patterns"
#endif

const int GRID_HEIGHT = 256;
const int GRID_WIDTH = 256;
std::vector<unsigned char> grid(GRID_WIDTH * GRID_HEIGHT, 0);

// -- Shader --
const char* vertSrc = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    out vec2 uv;
    void main(){
        uv = aPos * 0.5 + 0.5;
        gl_Position = vec4(aPos, 0.0, 1.0);
    }
)";

const char* fragSrc = R"(
    #version 330 core
    in vec2 uv;
    out vec4 FragColor;
    uniform sampler2D grid;
    uniform vec2 cam;
    uniform float zoom;
    uniform vec2 gridSize;
    void main(){
        vec2 g = cam + (uv - 0.5) / zoom;
        float id = texture(grid, g).r * 255.0;
        vec3 bg = vec3(0.05, 0.05, 0.10);
        vec3 col = bg;
        if (id >= 0.5) {
            float t = fract(id * 0.618);
            col = mix(vec3(0.75, 0.88, 1.00), vec3(1.00, 0.92, 0.80), t);
        }
        if (zoom >= 8.0) {
            vec2 f = fract(g * gridSize);
            if (f.x < 0.06 || f.y < 0.06) col *= 0.7;
        }
        FragColor = vec4(col, 1.0);
    }
)";

GLuint compileShader(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok){
        char log[512];
        glGetShaderInfoLog(s, 512, nullptr, log);
        std::cerr << "Shader error:\n" << log << "\n";
    }
    return s;
}

GLuint createProgram(){
    GLuint v = compileShader(GL_VERTEX_SHADER, vertSrc);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fragSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

struct Offset { int dx, dy; };

const std::vector<Offset> NEIGHBORS_SQUARE = {
    {-1,-1}, {0,-1}, {1,-1},
    {-1, 0},         {1, 0},
    {-1, 1}, {0, 1}, {1, 1},
};

const std::vector<Offset> NEIGHBORS_DIAMOND = {
    {0,-1}, {-1,0}, {1,0}, {0,1},
};

struct Pattern {
    std::vector<Offset> offsets;
};

std::vector<Pattern> patterns;
std::vector<std::string> patternNames;
int currentPattern = -1;

bool loadPatternFile(const std::filesystem::path& path, Pattern& out) {
    std::ifstream f(path);
    if (!f) return false;

    std::vector<std::string> rows;
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        rows.push_back(line);
    }
    if (rows.empty() || rows.size() > 64) return false;

    size_t w = rows[0].size();
    if (w == 0 || w > 64) return false;
    for (const auto& r : rows)
        if (r.size() != w) return false;

    out.offsets.clear();
    int h = (int)rows.size();
    for (int row = 0; row < h; row++)
        for (int x = 0; x < (int)w; x++)
            if (rows[row][x] == '#')
                out.offsets.push_back({ x - (int)w / 2, (h - 1 - row) - h / 2 });  // flip y, center on w/2,h/2
    return !out.offsets.empty();
}

void loadPatterns() {
    namespace fs = std::filesystem;
    patterns.clear();
    patternNames.clear();

    if (!fs::exists(PATTERN_DIR)) {
        std::cerr << "Pattern folder not found: " << PATTERN_DIR << "\n";
        return;
    }

    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(PATTERN_DIR))
        if (e.path().extension() == ".txt") files.push_back(e.path());
    std::sort(files.begin(), files.end());

    for (const auto& p : files) {
        if (patterns.size() >= 8) break;
        Pattern pat;
        if (loadPatternFile(p, pat)) {
            patterns.push_back(pat);
            patternNames.push_back(p.stem().string());
        } else {
            std::cerr << "Skipped " << p.filename() << " (need a rectangle of # and . up to 64x64)\n";
        }
    }

    std::cout << "Key 1: solid\n";
    for (size_t i = 0; i < patterns.size(); i++)
        std::cout << "Key " << i + 2 << ": " << patternNames[i] << "\n";
    if (currentPattern >= (int)patterns.size()) currentPattern = -1;
}

// -- Crystals --
struct Crystal {
    double interval;
    double nextStep;
    std::vector<Offset> shape;
    int reach = 1; 
    int minX, maxX, minY, maxY;
    bool active = true;
};
std::vector<Crystal> crystals;
std::mt19937 rng(std::random_device{}());

bool paused = false;
double speed = 0.3; 
float zoom = 1.0f, camX = 0.5f, camY = 0.5f;
bool panning = false;
double lastMx = 0, lastMy = 0;

void clampCam() {
    float half = 0.5f / zoom;
    camX = std::min(std::max(camX, half), 1.0f - half);
    camY = std::min(std::max(camY, half), 1.0f - half);
}

bool stepCrystal(int id, Crystal& c) {
    std::vector<unsigned char> next = grid;
    bool grew = false;

    int y0 = std::max(0, c.minY - c.reach), y1 = std::min(GRID_HEIGHT - 1, c.maxY + c.reach);
    int x0 = std::max(0, c.minX - c.reach), x1 = std::min(GRID_WIDTH - 1,  c.maxX + c.reach);

    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (grid[y * GRID_WIDTH + x] != 0) continue;

            for (const Offset& o : c.shape) {
                int nx = x - o.dx;
                int ny = y - o.dy;
                if (nx < 0 || nx >= GRID_WIDTH || ny < 0 || ny >= GRID_HEIGHT) continue;
                if (grid[ny * GRID_WIDTH + nx] == id) {
                    next[y * GRID_WIDTH + x] = id;
                    grew = true;
                    c.minX = std::min(c.minX, x); c.maxX = std::max(c.maxX, x);
                    c.minY = std::min(c.minY, y); c.maxY = std::max(c.maxY, y);
                    break;
                }
            }
        }
    }
    grid.swap(next);
    return grew;
}

void stepAllOnce() {
    for (size_t i = 0; i < crystals.size(); i++) {
        if (!crystals[i].active) continue;
        if (!stepCrystal((int)i + 1, crystals[i])) crystals[i].active = false;
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        panning = (action == GLFW_PRESS);
        glfwGetCursorPos(window, &lastMx, &lastMy);
        return;
    }
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    if (crystals.size() >= 255) return;

    double mx, my;
    glfwGetCursorPos(window, &mx, &my);
    int winW, winH;
    glfwGetWindowSize(window, &winW, &winH);

    float u = (float)(mx / winW), v = (float)((winH - my) / winH);
    float gu = camX + (u - 0.5f) / zoom;
    float gv = camY + (v - 0.5f) / zoom;
    int gx = (int)std::floor(gu * GRID_WIDTH);
    int gy = (int)std::floor(gv * GRID_HEIGHT);
    if (gx < 0 || gx >= GRID_WIDTH || gy < 0 || gy >= GRID_HEIGHT) return;
    if (grid[gy * GRID_WIDTH + gx] != 0) return;

    std::uniform_real_distribution<double> dist(0.03, 0.15);
    Crystal c;
    c.interval = dist(rng);
    c.nextStep = glfwGetTime() + c.interval / speed;
    c.shape = (currentPattern >= 0) ? patterns[currentPattern].offsets : NEIGHBORS_SQUARE;
    c.reach = 1;
    for (const Offset& o : c.shape)
        c.reach = std::max(c.reach, std::max(std::abs(o.dx), std::abs(o.dy)));
    c.minX = c.maxX = gx;
    c.minY = c.maxY = gy;
    crystals.push_back(c);

    std::cout << "Crystal " << crystals.size() << " interval: " << c.interval << "\n";
    grid[gy * GRID_WIDTH + gx] = (unsigned char)crystals.size();
}

void scrollCallback(GLFWwindow* window, double xoff, double yoff) {
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);
    int ww, wh;
    glfwGetWindowSize(window, &ww, &wh);
    float u = (float)(mx / ww), v = (float)((wh - my) / wh);

    float gu = camX + (u - 0.5f) / zoom;
    float gv = camY + (v - 0.5f) / zoom;
    zoom *= (yoff > 0) ? 1.25f : 0.8f;
    zoom = std::min(std::max(zoom, 1.0f), 64.0f);
    camX = gu - (u - 0.5f) / zoom;
    camY = gv - (v - 0.5f) / zoom;
    clampCam();
}

void cursorCallback(GLFWwindow* window, double mx, double my) {
    if (panning) {
        int ww, wh;
        glfwGetWindowSize(window, &ww, &wh);
        camX -= (float)((mx - lastMx) / ww) / zoom;
        camY += (float)((my - lastMy) / wh) / zoom;
        clampCam();
    }
    lastMx = mx;
    lastMy = my;
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_R) {
        std::fill(grid.begin(), grid.end(), 0);
        crystals.clear();
    }
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9) {
        int idx = key - GLFW_KEY_2;
        currentPattern = (idx >= 0 && idx < (int)patterns.size()) ? idx : -1;
        std::cout << "Pattern: " << (currentPattern < 0 ? "solid" : patternNames[currentPattern]) << "\n";
    }
    if (key == GLFW_KEY_SPACE) {
        paused = !paused;
        if (!paused) {
            double now = glfwGetTime();
            for (auto& c : crystals) c.nextStep = now + c.interval / speed;
        }
        std::cout << (paused ? "Paused\n" : "Running\n");
    }
    if (key == GLFW_KEY_N && paused) stepAllOnce();

    if (key == GLFW_KEY_UP)   { speed = std::min(speed * 1.25, 10.0);  std::cout << "Speed: " << speed << "\n"; }
    if (key == GLFW_KEY_DOWN) { speed = std::max(speed * 0.8, 0.02);   std::cout << "Speed: " << speed << "\n"; }

    if (key == GLFW_KEY_L) loadPatterns();
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "Crystallize", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load GLAD\n";
        return -1;
    }
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetCursorPosCallback(window, cursorCallback);
    loadPatterns();

    GLuint program = createProgram();
    float quad[] = {
        -1.f, -1.f,   1.f, -1.f,   1.f,  1.f,
        -1.f, -1.f,   1.f,  1.f,  -1.f,  1.f,
    };
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, GRID_WIDTH, GRID_HEIGHT, 0, GL_RED, GL_UNSIGNED_BYTE, grid.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "grid"), 0);
    GLint locCam  = glGetUniformLocation(program, "cam");
    GLint locZoom = glGetUniformLocation(program, "zoom");
    GLint locSize = glGetUniformLocation(program, "gridSize");

    while (!glfwWindowShouldClose(window)) {
        
        if (!paused) {
            double now = glfwGetTime();
            for (size_t i = 0; i < crystals.size(); i++) {
                Crystal& c = crystals[i];
                if (!c.active || now < c.nextStep) continue;
                if (!stepCrystal((int)i + 1, c)) c.active = false;
                c.nextStep = now + c.interval / speed;
            }
        }

        glBindTexture(GL_TEXTURE_2D, tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GRID_WIDTH, GRID_HEIGHT, GL_RED, GL_UNSIGNED_BYTE, grid.data());

        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(program);
        glUniform2f(locCam, camX, camY);
        glUniform1f(locZoom, zoom);
        glUniform2f(locSize, (float)GRID_WIDTH, (float)GRID_HEIGHT);

        glDrawArrays(GL_TRIANGLES, 0, 6);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}