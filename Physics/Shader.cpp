#include "Shader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include "glm/gtc/type_ptr.hpp"

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath) {
    loadFromFiles(vertexPath, fragmentPath);
}

Shader::~Shader() {
    cleanup();
}

void Shader::cleanup() {
    if (mProgram) {
        glDeleteProgram(mProgram);
        mProgram = 0;
    }
}

std::string Shader::readFile(const std::string& path) {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file) {
        std::cerr << "Shader::readFile - cannot open file: " << path << "\n";
        return std::string();
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

bool Shader::compileShader(GLuint shader, const std::string& src) {
    const char* cstr = src.c_str();
    glShaderSource(shader, 1, &cstr, nullptr);
    glCompileShader(shader);

    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        std::string log;
        log.resize(len);
        glGetShaderInfoLog(shader, len, nullptr, &log[0]);
        std::cerr << "Shader compile error:\n" << log << "\n";
        return false;
    }
    return true;
}

bool Shader::linkProgram(GLuint vert, GLuint frag) {
    mProgram = glCreateProgram();
    glAttachShader(mProgram, vert);
    glAttachShader(mProgram, frag);
    glLinkProgram(mProgram);

    GLint status = GL_FALSE;
    glGetProgramiv(mProgram, GL_LINK_STATUS, &status);
    if (status == GL_FALSE) {
        GLint len = 0;
        glGetProgramiv(mProgram, GL_INFO_LOG_LENGTH, &len);
        std::string log;
        log.resize(len);
        glGetProgramInfoLog(mProgram, len, nullptr, &log[0]);
        std::cerr << "Program link error:\n" << log << "\n";
        glDeleteProgram(mProgram);
        mProgram = 0;
        return false;
    }
    glDetachShader(mProgram, vert);
    glDetachShader(mProgram, frag);
    return true;
}

bool Shader::loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    cleanup();

    std::string vertSrc = readFile(vertexPath);
    std::string fragSrc = readFile(fragmentPath);

    if (vertSrc.empty()) {
        std::cerr << "Vertex shader source empty: " << vertexPath << "\n";
        return false;
    }
    if (fragSrc.empty()) {
        std::cerr << "Fragment shader source empty: " << fragmentPath << "\n";
        return false;
    }

    GLuint vert = glCreateShader(GL_VERTEX_SHADER);
    GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);

    bool okVert = compileShader(vert, vertSrc);
    bool okFrag = compileShader(frag, fragSrc);

    if (!okVert || !okFrag) {
        glDeleteShader(vert);
        glDeleteShader(frag);
        return false;
    }

    if (!linkProgram(vert, frag)) {
        glDeleteShader(vert);
        glDeleteShader(frag);
        return false;
    }

    glDeleteShader(vert);
    glDeleteShader(frag);

    return true;
}

void Shader::use() const {
    if (mProgram) glUseProgram(mProgram);
}

void Shader::unuse() const {
    glUseProgram(0);
}

void Shader::setBool(const std::string& name, bool value) const {
    if (!mProgram) return;
    glUniform1i(glGetUniformLocation(mProgram, name.c_str()), (int)value);
}
void Shader::setInt(const std::string& name, int value) const {
    if (!mProgram) return;
    glUniform1i(glGetUniformLocation(mProgram, name.c_str()), value);
}
void Shader::setFloat(const std::string& name, float value) const {
    if (!mProgram) return;
    glUniform1f(glGetUniformLocation(mProgram, name.c_str()), value);
}
void Shader::setVec3(const std::string& name, const glm::vec3& v) const {
    if (!mProgram) return;
    glUniform3fv(glGetUniformLocation(mProgram, name.c_str()), 1, glm::value_ptr(v));
}
void Shader::setMat4(const std::string& name, const glm::mat4& m) const {
    if (!mProgram) return;
    glUniformMatrix4fv(glGetUniformLocation(mProgram, name.c_str()), 1, GL_FALSE, glm::value_ptr(m));
}
