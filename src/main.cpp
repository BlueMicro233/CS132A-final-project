#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/glad.h>

#include <array>
#include <cstdio>
#include <string>
#include <vector>

#include "renderer/renderer.h"
#include "scene/obj_loader.h"

void reportGlfwError(int errorCode, const char* description)
{
    std::fprintf(stderr, "GLFW error %d: %s\n", errorCode, description);
}

void resizeFramebuffer(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

int main()
{
    glfwSetErrorCallback(reportGlfwError);

    if (glfwInit() != GLFW_TRUE) {
        std::fprintf(stderr, "Failed to initialize GLFW.\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "main", nullptr, nullptr);
    if (window == nullptr) {
        std::fprintf(stderr, "Failed to create window.\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::fprintf(stderr, "Failed to load OpenGL functions.\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, resizeFramebuffer);

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    const std::array<std::string, 3> modelPaths = {
        std::string(ASSET_DIR) + "/bunny.obj",
        std::string(ASSET_DIR) + "/lucy.obj",
        std::string(ASSET_DIR) + "/tdsg.obj"
    };
    std::vector<Mesh> meshes(modelPaths.size());
    for (std::size_t index = 0; index < modelPaths.size(); ++index) {
        if (!loadObj(modelPaths[index], meshes[index])) {
            glfwDestroyWindow(window);
            glfwTerminate();
            return 1;
        }
    }

    int exitCode = 0;
    {
        Renderer renderer;
        const std::string hdrPath = std::string(ASSET_DIR) + "/daytime.hdr";
        if (!renderer.initialize(meshes, hdrPath)) {
            exitCode = 1;
        } else {
            while (glfwWindowShouldClose(window) == GLFW_FALSE) {
                if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }

                glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
                renderer.draw(framebufferWidth, framebufferHeight);
                glfwSwapBuffers(window);
                glfwPollEvents();
            }
        }
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
