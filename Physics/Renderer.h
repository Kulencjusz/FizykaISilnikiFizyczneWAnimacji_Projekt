#pragma once
#include <GL/glew.h>
#include "glm/glm.hpp"
#include "Shader.h"
#include <vector>

class Renderer {
public:
    Renderer();
    ~Renderer();
    struct Mesh {
        GLuint vao = 0, vbo = 0;
        size_t vertexCount = 0;
    };
    Mesh mQuadMesh;
    Mesh mTriangleMesh;
    Mesh mCircleCache;
    int mCircleSegments = 0;

    glm::mat4 mView;
    glm::mat4 mProjection;
    GLuint loadTexture(const char* path);
    void drawRectangle(
        const Shader& shader,
        const glm::vec3& position,
        const glm::vec3& size,
        const glm::vec3& rotationEulerDeg,
        GLuint textureID = 0);

    void drawTriangle(
        const Shader& shader,
        const glm::vec3& position,
        float size,
        const glm::vec3& rotationEulerDeg,
        GLuint textureID = 0);

    void drawCircle(
        const Shader& shader,
        const glm::vec3& position,
        float radius,
        const glm::vec3& rotationEulerDeg,
        GLuint textureID = 0,
        int segments = 64);

    void drawLine(
        const Shader& shader,
        const glm::vec3& from,
        const glm::vec3& to
    );


    void setViewMatrix(const glm::mat4& view) { mView = view; }
    void setProjectionMatrix(const glm::mat4& proj) { mProjection = proj; }

private:

    void initQuad();
    void initTriangle();
    void generateCircle(int segments);

    void renderMesh(
        const Mesh& mesh,
        const Shader& shader,
        const glm::mat4& model,
        GLuint textureID);
};
