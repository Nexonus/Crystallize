#pragma once
#include <glad/glad.h>
#include <vector>
#include <algorithm>
#include <cstdint>
#include "grid.h"

struct Renderer{
    GLuint tex = 0, prog = 0, vao = 0;
    std::vector<uint8_t>pixels;

    void init(int w, int h){

        const char* vert_shader = R"(#version 330 core
            out vec2 uv;
            void main() {
                vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
                uv = vec2(p.x, 1.0 - p.y);
                gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
            })";
        const char* frag_shader = R"(#version 330 core
            in vec2 uv;
            out vec4 color;
            uniform sampler2D tex;
            void main() { color = texture(tex, uv); }
        )";

        GLuint vert = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vert, 1, &vert_shader, nullptr); glCompileShader(vert);
        GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(frag, 1, &frag_shader, nullptr); glCompileShader(frag);
        prog = glCreateProgram();
        glAttachShader(prog, vert);
        glAttachShader(prog, frag);
        glLinkProgram(prog);
        glDeleteShader(vert); glDeleteShader(frag);

        glGenVertexArrays(1, &vao);
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);  // BIND TEX
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        pixels.resize(w * h * 4);
    }

    void draw(const Grid& g){
        for (int i =0; i<g.width * g.height; i++){
            const Cell& c = g.cells[i];
            float r, gr, b;
            if (c.type == CellType::Liquid) {
                float t = std::min(c.concentration, 1.5f) / 1.5f;   // faint tint shows gradients
                r = 15 + 20 * t; gr = 25 + 30 * t; b = 55 + 40 * t;
            } else {
                float d = c.defect;                                  // clear bluish -> opaque white
                r = 150 + 100 * d; gr = 185 + 65 * d; b = 215 + 40 * d;
            }
            pixels[i*4+0] = (uint8_t)r;  pixels[i*4+1] = (uint8_t)gr;
            pixels[i*4+2] = (uint8_t)b;  pixels[i*4+3] = 255;
        }
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, g.width, g.height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        glUseProgram(prog);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
};