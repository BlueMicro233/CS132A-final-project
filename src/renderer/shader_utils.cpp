#include "shader_utils.h"

#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace shaderUtils {

namespace {

GLuint compileShader(GLenum type, const std::string& source)
{
    GLuint shader = glCreateShader(type);
    const char* sourceText = source.c_str();
    glShaderSource(shader, 1, &sourceText, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE) {
        std::array<char, 1024> message{};
        glGetShaderInfoLog(shader, 1024, nullptr, message.data());
        std::fprintf(stderr, "Shader compilation failed: %s\n", message.data());
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint linkProgram(GLuint firstShader, GLuint secondShader)
{
    GLuint program = glCreateProgram();
    glAttachShader(program, firstShader);
    glAttachShader(program, secondShader);
    glLinkProgram(program);
    glDeleteShader(firstShader);
    glDeleteShader(secondShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        std::array<char, 1024> message{};
        glGetProgramInfoLog(program, 1024, nullptr, message.data());
        std::fprintf(stderr, "Shader program linking failed: %s\n", message.data());
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

} // namespace

std::string loadSource(const std::string& fileName)
{
    std::ifstream shaderFile(std::string(SHADER_DIR) + "/" + fileName, std::ios::binary);
    return {std::istreambuf_iterator<char>(shaderFile), std::istreambuf_iterator<char>()};
}

GLuint createGraphicsProgram(const std::string& vertexSource,
                             const std::string& fragmentSource)
{
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    return linkProgram(vertexShader, fragmentShader);
}

GLuint createComputeProgram(const std::string& source)
{
    GLuint computeShader = compileShader(GL_COMPUTE_SHADER, source);
    if (computeShader == 0) {
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, computeShader);
    glLinkProgram(program);
    glDeleteShader(computeShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        std::array<char, 1024> message{};
        glGetProgramInfoLog(program, 1024, nullptr, message.data());
        std::fprintf(stderr, "Compute shader linking failed: %s\n", message.data());
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

} // namespace shaderUtils
