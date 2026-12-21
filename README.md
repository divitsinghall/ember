# Ember

Ember is a real-time 3D renderer for glTF models, written in C++17 on OpenGL 4.1 core with GLSL 410 shaders.

![Sponza with shadows and the settings panel](docs/images/sponza.png)

![DamagedHelmet](docs/images/helmet.png)

## Features

- **Window and context:** GLFW window with an OpenGL 4.1 core, forward-compatible context that handles resize and minimize.
- **Fly camera:** WASD movement and right-drag mouse look using Euler angles with GLM `lookAt` and `perspective`.
- **RAII GL classes:** Shader, Texture, Mesh and Framebuffer each free their GL objects in the destructor and cannot be copied.
- **glTF loading:** cgltf loads meshes, node transforms and all five PBR material textures with their factors; tangents come from the file or are computed per triangle.
- **PBR shading:** Cook-Torrance (GGX distribution, Smith geometry, Fresnel-Schlick) with one directional light and up to 16 point lights, normal mapping, occlusion, emissive and alpha-mask cutouts.
- **Shadows:** 2048 x 2048 directional shadow map with 3 x 3 PCF and a slope-scaled depth bias, with the light frustum fitted to the model's bounds.
- **HDR and gamma:** the scene renders into a 16-bit float framebuffer, then exposure tonemapping and gamma correction; color textures are sampled as sRGB.
- **Settings panel:** Dear ImGui controls for light direction, color and intensity, exposure, point light count, shadow bias and a shadows toggle.

## Build and run (macOS)

Requirements: Xcode Command Line Tools (`xcode-select --install`), CMake 3.20 or newer, and git. GLFW, GLM, Dear ImGui, cgltf and stb_image download on the first CMake configure.

Run every command from the repository root, since the script and the program use paths relative to it.

```
./assets/download_models.sh
cmake -S . -B build
cmake --build build
./build/ember
./build/ember assets/models/Sponza/Sponza.gltf
```

The download script fetches DamagedHelmet and Sponza from the Khronos glTF-Sample-Assets repository into `assets/models`. With no argument, Ember opens DamagedHelmet.

Controls: hold the right mouse button and move the mouse to look around, and use WASD to move.

## Status

Performance measurements (GPU timers per pass and a benchmark mode) and deferred shading are in progress.
