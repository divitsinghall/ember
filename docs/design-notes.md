# Design notes

## FR1: Window and OpenGL context

- GLFW window with an OpenGL 4.1 core, forward-compatible context (macOS needs forward-compatible), functions loaded with glad 0.1.36 generated for 4.1 core.
- Follows LearnOpenGL "Hello Window". GLFW and GLM come from CMake FetchContent; glad is committed under third_party/glad.
- Resize: the viewport is set from glfwGetFramebufferSize every frame instead of in a resize callback. It is one call and always matches the real pixel size on high-DPI screens.
- Minimize: a 0 x 0 framebuffer skips the frame and blocks in glfwWaitEvents, so no GL calls run with an empty viewport.
- Debug builds call checkGlError(passName) after each pass; glDebugMessageCallback is not in GL 4.1.

## FR2: Fly camera

- Camera class with position, yaw and pitch, following the LearnOpenGL "Camera" chapter (Euler angles, glm::lookAt, glm::perspective).
- WASD moves at 3 m/s scaled by frame time; the mouse turns the view only while the right button is held, so the cursor stays free for the ImGui panel later.
- Input is polled each frame with glfwGetKey and glfwGetCursorPos instead of GLFW callbacks, which avoids global state or a window user pointer.
- Pitch is clamped to plus or minus 89 degrees so lookAt never gets a front vector parallel to world up. A quaternion camera would avoid the clamp but is not needed for a fly camera.
- The projection takes the aspect ratio as a parameter and is rebuilt every frame from the framebuffer size, so a resize needs no extra code.
