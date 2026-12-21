# Design notes

## FR1: Window and OpenGL context

- GLFW window with an OpenGL 4.1 core, forward-compatible context (macOS needs forward-compatible), functions loaded with glad 0.1.36 generated for 4.1 core.
- Follows LearnOpenGL "Hello Window". GLFW and GLM come from CMake FetchContent; glad is committed under third_party/glad.
- Resize: the viewport is set from glfwGetFramebufferSize every frame instead of in a resize callback. It is one call and always matches the real pixel size on high-DPI screens.
- Minimize: a 0 x 0 framebuffer skips the frame and blocks in glfwWaitEvents, so no GL calls run with an empty viewport.
- Debug builds call checkGlError(passName) after each pass; glDebugMessageCallback is not in GL 4.1.
