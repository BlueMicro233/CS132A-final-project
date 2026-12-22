#include "bruteforce.h"

#include "../renderer/shader_utils.h"

BruteForce::~BruteForce()
{
    glDeleteBuffers(1, &triangleBuffer_);
    glDeleteProgram(computeProgram_);
}

bool BruteForce::initialize(const std::vector<Triangle>& triangles)
{
    computeProgram_ = shaderUtils::createComputeProgram(shaderUtils::loadSource("raytrace.comp"));

    glGenBuffers(1, &triangleBuffer_);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, triangleBuffer_);
    glBufferData(GL_SHADER_STORAGE_BUFFER,
                 static_cast<GLsizeiptr>(triangles.size() * sizeof(Triangle)),
                 triangles.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, triangleBuffer_);

    return computeProgram_ != 0;
}

void BruteForce::dispatch(const TraceFrame& frame)
{
    glUseProgram(computeProgram_);
    glUniform2i(glGetUniformLocation(computeProgram_, "outputSize"), frame.width, frame.height);
    glUniformMatrix4fv(glGetUniformLocation(computeProgram_, "inverseViewProjection"), 1,
                       GL_FALSE, &frame.inverseViewProjection[0][0]);
    glUniform3fv(glGetUniformLocation(computeProgram_, "cameraPosition"), 1,
                 &frame.cameraPosition[0]);
    glUniform1i(glGetUniformLocation(computeProgram_, "environmentMap"), 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, frame.environmentTexture);
    glBindImageTexture(0, frame.outputTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, triangleBuffer_);
    glDispatchCompute(static_cast<GLuint>((frame.width + 7) / 8),
                      static_cast<GLuint>((frame.height + 7) / 8), 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
}
