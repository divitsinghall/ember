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
- **GPU timers:** `GL_TIME_ELAPSED` queries time the shadow, forward, tonemap and UI passes; each result is read a frame later once it is available, and the panel shows milliseconds per pass next to the CPU frame time.
- **Benchmark mode:** `ember model.gltf --bench --frames 500 --out results.csv` renders from a fixed viewpoint at 1920 x 1080 with vsync off, skips 60 warmup frames, writes milliseconds per pass for every frame to a CSV and prints the average, p50 and p95; `--shadow-size N` and `--no-cull` change one setting per run.
- **Frustum culling:** each mesh's world-space bounding box is tested against the camera's six frustum planes, following the LearnOpenGL Frustum Culling article; the panel has a toggle and shows drawn and culled mesh counts.

## Results

### E1: Shadow map size (culling on)

| Shadow map | Shadow pass GPU p50 | Shadow map memory |
| --- | --- | --- |
| 1024 x 1024 | 0.334 ms | about 4 MB |
| 2048 x 2048 | 0.487 ms | about 16 MB |
| 4096 x 4096 | 0.903 ms | about 64 MB |

4096 costs 1.85x the GPU time of 2048 for 4x the memory, so 2048 is the default.

### E2: Frustum culling (2048 x 2048 shadow map)

| Culling | Meshes drawn | Forward pass GPU p50 | Forward pass GPU p95 |
| --- | --- | --- | --- |
| Off | 103 | 1.383 ms | 1.506 ms |
| On | 45 | 1.244 ms | 1.313 ms |
| Change | 56% fewer | 10% less | 13% less |

Culling removes over half the draws but only 10% of forward time, because Sponza's meshes are grouped by material and the large ones that span the building stay in view.

**Method:** Apple M5 Pro, macOS, 1920 x 1080 framebuffer, Release build, vsync off, Sponza from a fixed viewpoint. Each run skips 60 warmup frames and records 500. Every setting ran 3 times, interleaved with the other settings, and the tables report the median of the three runs' p50 values (and of their p95 values for E2). GPU times come from OpenGL timer queries. Shadow map memory assumes 4 bytes per texel, because OpenGL does not report the real allocation. The CSVs are in [bench/results/](bench/results/), and [bench/run_experiments.sh](bench/run_experiments.sh) reproduces them.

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

Deferred shading and memory totals in progress.
