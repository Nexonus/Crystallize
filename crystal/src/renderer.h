#pragma once
#include "simulation.h"
#include "camera.h"
#include <vector>
#include <iostream>

struct RendererState{
    GLuint shaderProgram = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint gridTex = 0;
    int texWidth = 0;
    int texHeight = 0;
    std::vector<uint8_t> uploadBuffer;
};

inline RendererState renderer;
inline const char* vertexShaderSrc =R"(

#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 vTexCoord;
void main(){ 
    gl_Position = vec4(aPos, 0.0, 1.0);
    vTexCoord = aTexCoord;
}

)";
// Shaders for dummies:
/*
glPosition, we take the 2D quad corner aPos Normalized Device Coordinates (NDC)
and convert it into a 4D space coords, so we add extra dim
We then pass the texture coordinates to the fragment shader.
*/

inline const char* fragmentShaderSrc = R"(

#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;

uniform usampler2D uGridTex;
uniform vec2 uPan;
uniform float uZoom;

void main(){
    vec2 uv = ((vTexCoord - 0.5) / uZoom + 0.5 - uPan); 
    // Match UV coordinates when panning the camera
    // Also draw dark borders outside of grid bounds.
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0){
        FragColor = vec4(0.02, 0.03, 0.05, 1.0);
        return;
    }
    uvec2 cell = texture(uGridTex, uv).rg;
    uint state = cell.r;
    // We have 3 states - Solid, Empty, Replaceable.
    uint owner = cell.g;   
    // We use Red and Green channels to store information about
    // the state and owner of the cell.

    if (state == 0u){
        FragColor = vec4(0.05, 0.07, 0.11, 1.0);
        return;
    }
    vec3 baseColor = vec3(0.65, 0.88, 1.00);
    if (owner == 1u){
        baseColor = vec3(0.95, 0.72, 0.35);
    }
    else if (owner == 2u){
        baseColor = vec3(0.75, 0.55, 0.98);
    }
    
    if (state == 1u){
        baseColor *= 0.68;
    }// Dimmin replaceable layers.
    
    FragColor = vec4(baseColor, 1.0);
})";

inline GLuint compileShader(GLenum type, const char* src){
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint compOk = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compOk);
    if (!compOk){
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr<<"Shader compilation failed:\n"<<infoLog << "\n";
    }
    return shader;
}

inline void initRenderer(){
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSrc);
    renderer.shaderProgram = glCreateProgram();
    glAttachShader(renderer.shaderProgram, vs);
    glAttachShader(renderer.shaderProgram, fs);
    glLinkProgram(renderer.shaderProgram);

    GLint linkOk = 0;
    glGetProgramiv(renderer.shaderProgram, GL_LINK_STATUS, &linkOk);
    if (!linkOk){
        char infoLog[512];
        glGetProgramInfoLog(renderer.shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader linking failed:\n" << infoLog << "\n";
    }
    glDeleteShader(vs);
    glDeleteShader(fs); // After loading these we can free them from memory.
    float quadVertices[] = {
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,

        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 1.0f
    };
    glGenVertexArrays(1, &renderer.vao);
    glGenBuffers(1, &renderer.vbo); // Generate VAO and VBO from renderer.
    glBindVertexArray(renderer.vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    // How should we interpret the data, here's a quick explanation:
    /*
    So a square is composed of two triangles in OpenGl:

    AAA               B
    AA      and      BB
    A               BBB

    We need to tell the buffer how should we read the bytes,
    essentially we tell it to take 4 floats total for each vertex. 
    There's no extra byte for colour or other properties right now.

    Then we assemble it into a single quad, which is our square.
    */
    glGenTextures(1, &renderer.gridTex);
    glBindTexture(GL_TEXTURE_2D, renderer.gridTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

inline void render(const Grid& g, const Camera& cam){
    if (g.width <= 0 || g.height <= 0) return;
    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glBindTexture(GL_TEXTURE_2D, renderer.gridTex);
    if (renderer.texWidth != g.width || renderer.texHeight != g.height){
        renderer.texWidth = g.width;
        renderer.texHeight = g.height;
        renderer.uploadBuffer.resize(static_cast<size_t>(g.width) * g.height * 2);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8UI, g.width, g.height, 0,
            GL_RG_INTEGER, GL_UNSIGNED_BYTE, nullptr);
    }
    size_t cellCount = static_cast<size_t>(g.width) * g.height;
    if (g.state.size() < cellCount || g.owner.size() < cellCount) return; // If grid was constructed without initSimulation we'd go out of bounds.
    for(size_t i = 0; i < cellCount; ++i){
        renderer.uploadBuffer[i * 2 + 0] = static_cast<uint8_t>(g.state[i]);
        renderer.uploadBuffer[i * 2 + 1] = static_cast<uint8_t>(g.owner[i]);
    }
    glTexSubImage2D(GL_TEXTURE_2D, 0,0,0, g.width, g.height,
        GL_RG_INTEGER, GL_UNSIGNED_BYTE, renderer.uploadBuffer.data());
    
        glUseProgram(renderer.shaderProgram);
        glUniform1i(glGetUniformLocation(renderer.shaderProgram, "uGridTex"),0);
        glUniform2f(glGetUniformLocation(renderer.shaderProgram, "uPan"), cam.panX, cam.panY);
        glUniform1f(glGetUniformLocation(renderer.shaderProgram, "uZoom"),cam.zoom);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, renderer.gridTex);
        glBindVertexArray(renderer.vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
}