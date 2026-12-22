#include "renderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <array>
#include <cstdio>
#include <string>

namespace {

const char* objectVertexShader = R"(
#version 460 core
layout (location = 0) in vec3 position;
uniform mat4 modelViewProjection;

void main()
{
    gl_Position = modelViewProjection * vec4(position, 1.0);
}
)";

const char* objectFragmentShader = R"(
#version 460 core
uniform vec3 objectColor;
out vec4 fragmentColor;

void main()
{
    fragmentColor = vec4(objectColor, 1.0);
}
)";

const char* backgroundVertexShader = R"(
#version 460 core
out vec2 screenPosition;

void main()
{
    vec2 positions[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    screenPosition = positions[gl_VertexID];
    gl_Position = vec4(screenPosition, 1.0, 1.0);
}
)";

const char* backgroundFragmentShader = R"(
#version 460 core
in vec2 screenPosition;
uniform mat4 inverseViewProjection;
uniform vec3 cameraPosition;
uniform sampler2D environmentTexture;
out vec4 fragmentColor;

void main()
{
    vec4 worldPosition = inverseViewProjection * vec4(screenPosition, 1.0, 1.0);
    worldPosition /= worldPosition.w;
    vec3 direction = normalize(worldPosition.xyz - cameraPosition);
    vec2 uv = vec2(
        atan(direction.z, direction.x) * 0.15915494 + 0.5,
        asin(clamp(direction.y, -1.0, 1.0)) * 0.31830989 + 0.5
    );
    vec3 hdrColor = texture(environmentTexture, uv).rgb;
    vec3 displayColor = hdrColor / (hdrColor + vec3(1.0));
    fragmentColor = vec4(pow(displayColor, vec3(1.0 / 2.2)), 1.0);
}
)";

GLuint compileShader(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE) {
        std::array<char, 1024> message{};
        glGetShaderInfoLog(shader, static_cast<GLsizei>(message.size()), nullptr, message.data());
        std::fprintf(stderr, "Shader compilation failed: %s\n", message.data());
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint createProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        std::array<char, 1024> message{};
        glGetProgramInfoLog(program, static_cast<GLsizei>(message.size()), nullptr, message.data());
        std::fprintf(stderr, "Shader program linking failed: %s\n", message.data());
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

GLuint loadHdrTexture(const std::string& path)
{
    stbi_set_flip_vertically_on_load(true);
    int width = 0;
    int height = 0;
    int channels = 0;
    float* pixels = stbi_loadf(path.c_str(), &width, &height, &channels, 3);
    if (pixels == nullptr) {
        std::fprintf(stderr, "Could not load HDR image %s: %s\n", path.c_str(), stbi_failure_reason());
        return 0;
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    stbi_image_free(pixels);
    return texture;
}

} // namespace

Renderer::~Renderer()
{
    for (const GpuMesh& mesh : meshes_) {
        glDeleteBuffers(1, &mesh.vertexBuffer);
        glDeleteVertexArrays(1, &mesh.vertexArray);
    }
    glDeleteTextures(1, &hdrTexture_);
    glDeleteVertexArrays(1, &backgroundVertexArray_);
    glDeleteProgram(backgroundProgram_);
    glDeleteProgram(objectProgram_);
}

bool Renderer::initialize(const std::vector<Mesh>& meshes, const std::string& hdrPath)
{
    objectProgram_ = createProgram(objectVertexShader, objectFragmentShader);
    backgroundProgram_ = createProgram(backgroundVertexShader, backgroundFragmentShader);
    hdrTexture_ = loadHdrTexture(hdrPath);
    if (objectProgram_ == 0 || backgroundProgram_ == 0 || hdrTexture_ == 0) {
        return false;
    }

    glGenVertexArrays(1, &backgroundVertexArray_);
    meshes_.reserve(meshes.size());

    for (const Mesh& mesh : meshes) {
        GpuMesh gpuMesh;
        gpuMesh.vertexCount = static_cast<GLsizei>(mesh.triangleVertices.size());
        gpuMesh.center = mesh.center;
        gpuMesh.largestExtent = mesh.largestExtent;

        glGenVertexArrays(1, &gpuMesh.vertexArray);
        glGenBuffers(1, &gpuMesh.vertexBuffer);
        glBindVertexArray(gpuMesh.vertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, gpuMesh.vertexBuffer);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(mesh.triangleVertices.size() * sizeof(glm::vec3)),
                     mesh.triangleVertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glEnableVertexAttribArray(0);
        meshes_.push_back(gpuMesh);
    }

    return true;
}

void Renderer::draw(int framebufferWidth, int framebufferHeight) const
{
    const glm::vec3 cameraPosition(0.0F, 1.0F, 5.2F);
    const glm::mat4 view = glm::lookAt(cameraPosition, glm::vec3(0.0F, 0.45F, 0.0F),
                                       glm::vec3(0.0F, 1.0F, 0.0F));
    const glm::mat4 projection = glm::perspective(
        glm::radians(45.0F),
        static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight),
        0.1F, 100.0F);
    const glm::mat4 viewProjection = projection * view;

    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);
    glUseProgram(backgroundProgram_);
    glUniformMatrix4fv(glGetUniformLocation(backgroundProgram_, "inverseViewProjection"), 1,
                       GL_FALSE, glm::value_ptr(glm::inverse(viewProjection)));
    glUniform3fv(glGetUniformLocation(backgroundProgram_, "cameraPosition"), 1,
                 glm::value_ptr(cameraPosition));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdrTexture_);
    glUniform1i(glGetUniformLocation(backgroundProgram_, "environmentTexture"), 0);
    glBindVertexArray(backgroundVertexArray_);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    const std::array<glm::vec3, 3> colors = {
        glm::vec3(0.95F, 0.68F, 0.37F),
        glm::vec3(0.38F, 0.75F, 0.88F),
        glm::vec3(0.82F, 0.49F, 0.68F)
    };
    const std::array<float, 3> positions = {-1.65F, 0.0F, 1.65F};

    glEnable(GL_DEPTH_TEST);
    glUseProgram(objectProgram_);
    const GLint matrixLocation = glGetUniformLocation(objectProgram_, "modelViewProjection");
    const GLint colorLocation = glGetUniformLocation(objectProgram_, "objectColor");

    for (std::size_t index = 0; index < meshes_.size(); ++index) {
        const GpuMesh& mesh = meshes_[index];
        const glm::mat4 model =
            glm::translate(glm::mat4(1.0F), glm::vec3(positions[index], 0.0F, 0.0F)) *
            glm::scale(glm::mat4(1.0F), glm::vec3(1.35F / mesh.largestExtent)) *
            glm::translate(glm::mat4(1.0F), -mesh.center);
        glUniformMatrix4fv(matrixLocation, 1, GL_FALSE,
                           glm::value_ptr(viewProjection * model));
        glUniform3fv(colorLocation, 1, glm::value_ptr(colors[index]));
        glBindVertexArray(mesh.vertexArray);
        glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
    }
}

