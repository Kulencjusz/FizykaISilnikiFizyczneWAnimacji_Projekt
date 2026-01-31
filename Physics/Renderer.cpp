#include "Renderer.h"
#include "glm/gtc/matrix_transform.hpp"
#include <iostream>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image/stb_image.h"

Renderer::Renderer() {
    initQuad();
    initTriangle();
}

Renderer::~Renderer() {
    auto cleanupMesh = [](Mesh& m) {
        if (m.vbo) glDeleteBuffers(1, &m.vbo);
        if (m.vao) glDeleteVertexArrays(1, &m.vao);
        m = {};
        };

    cleanupMesh(mQuadMesh);
    cleanupMesh(mTriangleMesh);
    cleanupMesh(mCircleCache);
}

void Renderer::initQuad() {
    float vertices[] = {
        -0.5f, -0.5f, 0,     0,0,1,             0,0,
         0.5f, -0.5f, 0,     0,0,1,             1,0,
         0.5f,  0.5f,  0,     0,0,1,             1,1,

        -0.5f, -0.5f, 0,     0,0,1,             0,0,
         0.5f,  0.5f,  0,     0,0,1,             1,1,
        -0.5f,  0.5f,  0,     0,0,1,             0,1
    };

    mQuadMesh.vertexCount = 6;

    glGenVertexArrays(1, &mQuadMesh.vao);
    glGenBuffers(1, &mQuadMesh.vbo);

    glBindVertexArray(mQuadMesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mQuadMesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    GLsizei stride = sizeof(float) * 8;
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 3));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 6));

    glBindVertexArray(0);
}

void Renderer::initTriangle() {
    float v[] = {
        0.0f,  0.5f, 0,   0,0,1,   0.5f,1.0f,
       -0.5f, -0.3f, 0,   0,0,1,   0.0f,0.0f,
        0.5f, -0.3f, 0,   0,0,1,   1.0f,0.0f
    };

    mTriangleMesh.vertexCount = 3;

    glGenVertexArrays(1, &mTriangleMesh.vao);
    glGenBuffers(1, &mTriangleMesh.vbo);

    glBindVertexArray(mTriangleMesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mTriangleMesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);

    GLsizei stride = sizeof(float) * 8;
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 3));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 6));

    glBindVertexArray(0);
}

void Renderer::generateCircle(int segments) {
    if (mCircleCache.vao != 0 && segments == mCircleSegments)
        return;

    if (mCircleCache.vao) {
        glDeleteVertexArrays(1, &mCircleCache.vao);
        glDeleteBuffers(1, &mCircleCache.vbo);
        mCircleCache = {};
    }

    mCircleSegments = segments;

    std::vector<float> verts;
    verts.reserve(segments * 8);

    for (int i = 0; i < segments; i++) {
        float a0 = (float)i / segments * 2.f * 3.1415926f;
        float a1 = (float)(i + 1) / segments * 2.f * 3.1415926f;

        float x0 = cos(a0);
        float y0 = sin(a0);
        float x1 = cos(a1);
        float y1 = sin(a1);

        float tri[] = {
            0,0,0,   0,0,1,   0.5f,0.5f,
            x0,y0,0, 0,0,1,   (x0 * 0.5f + 0.5f),(y0 * 0.5f + 0.5f),
            x1,y1,0, 0,0,1,   (x1 * 0.5f + 0.5f),(y1 * 0.5f + 0.5f)
        };
        verts.insert(verts.end(), tri, tri + 24);
    }

    mCircleCache.vertexCount = segments * 3;

    glGenVertexArrays(1, &mCircleCache.vao);
    glGenBuffers(1, &mCircleCache.vbo);

    glBindVertexArray(mCircleCache.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mCircleCache.vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);

    GLsizei stride = sizeof(float) * 8;
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 3));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 6));

    glBindVertexArray(0);
}

void Renderer::renderMesh(const Mesh& mesh, const Shader& shader, const glm::mat4& model, GLuint textureID) {
    shader.use();

    shader.setMat4("uModel", model);
    shader.setMat4("uView", mView);
    shader.setMat4("uProjection", mProjection);

    if (textureID != 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        shader.setInt("uTexture", 0);
        shader.setFloat("uUseTexture", 1.0f);
    }
    else {
        shader.setFloat("uUseTexture", 0.0f);
    }

    glBindVertexArray(mesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)mesh.vertexCount);
    glBindVertexArray(0);
}

void Renderer::drawRectangle(
    const Shader& shader,
    const glm::vec3& position,
    const glm::vec3& size,
    const glm::vec3& rotationEulerDeg,
    GLuint textureID)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotationEulerDeg.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(rotationEulerDeg.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(rotationEulerDeg.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, size);

    renderMesh(mQuadMesh, shader, model, textureID);
}

void Renderer::drawTriangle(
    const Shader& shader,
    const glm::vec3& position,
    float size,
    const glm::vec3& rotationEulerDeg,
    GLuint textureID)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotationEulerDeg.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(rotationEulerDeg.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(rotationEulerDeg.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, glm::vec3(size));

    renderMesh(mTriangleMesh, shader, model, textureID);
}

void Renderer::drawCircle(
    const Shader& shader,
    const glm::vec3& position,
    float radius,
    const glm::vec3& rotationEulerDeg,
    GLuint textureID,
    int segments)
{
    generateCircle(segments);

    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotationEulerDeg.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(rotationEulerDeg.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(rotationEulerDeg.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, glm::vec3(radius));

    renderMesh(mCircleCache, shader, model, textureID);
}

void Renderer::drawLine(
    const Shader& shader,
    const glm::vec3& from,
    const glm::vec3& to)
{
    float vertices[] = {
        from.x, from.y, from.z,
        to.x,   to.y,   to.z
    };

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float), (void*)0
    );

    shader.use();
    glBindVertexArray(VAO);
    glDrawArrays(GL_LINES, 0, 2);

    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

GLuint Renderer::loadTexture(const char* path) {
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "Renderer::loadTexture - failed to load: " << path << "\n";
        return 0;
    }

    GLenum format = GL_RGB;
    if (nrChannels == 1) format = GL_RED;
    else if (nrChannels == 3) format = GL_RGB;
    else if (nrChannels == 4) format = GL_RGBA;

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);
    return tex;
}