// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>
#define GLFW_PLATFORM_EFI64DOS 0x00060006
#ifdef __cplusplus
extern "C" {
#endif
// XRGB8888. The pointer is invalidated by a resize or window destruction.
uint32_t *glfwGetEDOSFramebuffer(GLFWwindow *window,int *width,int *height);
int glfwPresentEDOS(GLFWwindow *window);
#ifdef __cplusplus
}
#endif
