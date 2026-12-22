#pragma once

#include <glad/glad.h>

#include <string>

namespace shaderUtils {

std::string loadSource(const std::string& fileName);
GLuint createGraphicsProgram(const std::string& vertexSource,
                             const std::string& fragmentSource);
GLuint createComputeProgram(const std::string& source);

} // namespace shaderUtils
