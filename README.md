# GLFW on EFI64-DOS

The downstream port builds [GLFW](https://github.com/glfw/glfw/tree/92dcf4ce74f2e2554a98fea09be7c705c17daa5a) in `glfw/upstream`. CMake adapts platform selection and monitor reporting in the build tree. The SDK installs the headers, static library and upstream zlib license. See the multimedia section of `system/README.md` for build instructions.

```cmake
find_package(glfw3 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE glfw)
```

Include `<GLFW/glfw3edos.h>`. Call `glfwInit()` and set `glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API)` before creating a window. The default platform is `GLFW_PLATFORM_EFI64DOS`. Use a single foreground window and main thread. OpenGL, Vulkan, gamepads and hardware cursor control are unavailable.

* Call `glfwGetEDOSFramebuffer(window, &width, &height)` to obtain a library-owned pixel array. Check for NULL. Each row contains width XRGB8888 pixels in top-down order. Reacquire the pointer after resize and never free it.
* Draw and call `glfwPresentEDOS(window)`. A zero result indicates failure.
* Poll or wait for events to dispatch keyboard, mouse, window resize and close callbacks.

Run `GLFWTEST` in a console or GUI terminal. Move the pointer to position the circle, click to change its color and press a letter to change the background. Escape exits and prints input counts.
