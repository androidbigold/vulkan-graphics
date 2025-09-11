#ifndef __UTILS_H__
#define __UTILS_H__

#include <iostream>
#include <sstream>
#include <set>

#define GLW_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

void TitleFps(GLFWwindow* pWindow, const char* windowTitle)
{
    static double time0 = glfwGetTime();
    static double time1;
    static double dt;
    static int dframe = -1;
    static std::stringstream info;

    time1 = glfwGetTime();
    dframe++;

    if ((dt = time1 - time0) >= 1) {
        info.precision(1);
        info << windowTitle << "    " << std::fixed << dframe / dt << " FPS";
        glfwSetWindowTitle(pWindow, info.str().c_str());
        info.str("");
        time0 = time1;
        dframe = 0;
    }
}

inline glm::mat4 FlipVertical(const glm::mat4& projection) {
    glm::mat4 _projection = projection;
    for (uint32_t i = 0; i < 4; i++)
        _projection[i][1] *= -1;  // flip Y axis
    return _projection;
}

#endif  /* __UTILS_H__ */ 