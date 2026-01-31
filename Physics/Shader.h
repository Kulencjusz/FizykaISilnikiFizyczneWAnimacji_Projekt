#pragma once
#include <string>
#include "glm/glm.hpp"
#include <GL/glew.h>

class Shader {
public:
    Shader() = default;
    Shader(const std::string& vertexPath, const std::string& fragmentPath);

    ~Shader();

    bool loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);

    void use() const;
    void unuse() const;

    GLuint getProgram() const { return mProgram; }

    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& v) const;
    void setMat4(const std::string& name, const glm::mat4& m) const;

    bool isValid() const { return mProgram != 0; }

private:
    GLuint mProgram = 0;

    std::string readFile(const std::string& path);
    bool compileShader(GLuint shader, const std::string& src);
    bool linkProgram(GLuint vert, GLuint frag);
    void cleanup();
};
