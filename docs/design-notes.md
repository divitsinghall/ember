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

## FR3: Shader, Texture and Mesh classes

- Shader, Texture and Mesh each own their GL objects, free them in the destructor and delete copy construction and assignment. They follow LearnOpenGL "Shaders", "Textures" and "Mesh".
- Shader throws std::runtime_error carrying the compile or link log; the caller decides to exit. Uniform locations are looked up on every set call instead of cached, which is simpler and fine at this scale.
- Texture loads RGBA8 through stb_image with mipmaps and repeat wrapping, without the vertical flip LearnOpenGL uses, because glTF UVs already start at the top-left. sRGB formats wait for gamma correction in FR7.
- No move constructors: owners will hold these in std::unique_ptr, which avoids hand-written move operations that must null out the old GL handle.
- Framebuffer is deferred to FR7, its first user.

## FR4 (part 1): glTF loading with base color

- Model loads a .gltf with cgltf: each primitive of each node becomes one Mesh, drawn with the node's world matrix from cgltf_node_transform_world, and each base color image is loaded once into a Texture. Follows LearnOpenGL "Model", with cgltf in place of Assimp.
- Shading is Lambert diffuse from one directional light plus a constant ambient term, as in LearnOpenGL "Basic Lighting" without the specular part. PBR replaces it in FR5.
- World matrices come straight from cgltf instead of a recursive walk of the node tree, which is less code and gives the same result.
- A mesh used by several nodes is uploaded once per node. Sharing it would need an extra index table; neither test model needs it so far.
- The parsed cgltf_data is held in a std::unique_ptr with cgltf_free as the deleter, so every error path frees it without a try/catch.

## FR4 (part 2): Full glTF materials, tangents and Sponza

- Each material holds base color, metallic-roughness, normal, occlusion and emissive textures plus the glTF factors. A missing texture becomes a 1 x 1 white texture (a flat normal for normal maps), so the factor alone gives the value, as the glTF spec defines.
- Tangents come from the file when present. Otherwise they are computed per triangle as in LearnOpenGL "Normal Mapping", summed at shared vertices, made perpendicular to the normal, and given a handedness sign so mirrored UVs still work.
- Triangles with zero UV area (DamagedHelmet has 10) are skipped, and a vertex left with no tangent gets any vector perpendicular to its normal. MikkTSpace would match the Khronos viewer exactly but is an extra library and much more code.
- Every image is loaded once up front, indexed by its glTF image index, instead of lazily on first use. That is simpler and both test models use all their images.
- The model path comes from the first command-line argument, with DamagedHelmet as the default.

## FR5: PBR shading

- Cook-Torrance with the GGX distribution, Schlick-GGX Smith geometry and Fresnel-Schlick, following LearnOpenGL "PBR Theory" and "PBR Lighting". One directional light and up to 16 point lights with inverse-square falloff, all in one forward pass.
- Normal mapping follows LearnOpenGL "Normal Mapping": the vertex shader builds the TBN matrix, re-orthogonalizes the tangent and takes the bitangent sign from the tangent's w. Tangents use the model matrix, normals its inverse transpose.
- Ambient is LearnOpenGL's constant 0.03 times albedo, scaled by the occlusion texture; the emissive texture times its factor is added last. Image-based lighting would give real ambient reflections but is a P2 non-goal.
- MASK materials discard below alphaCutoff; opaque materials use a cutoff of 0, which never discards, so the shader needs no alpha-mode flag. Face culling stays off, so double-sided leaves draw from both sides without extra state changes, and their back faces flip the normal (checked with gl_FrontFacing) as the glTF spec asks.
- The 16 point lights sit at fixed positions in two rows along Sponza's nave. Light values stay in linear space without tonemapping until FR7, so the directional light uses an intensity of 3 to keep lit surfaces readable.

## FR7: HDR, tonemapping and gamma correction

- The scene renders into a Framebuffer with a GL_RGBA16F color texture and a depth renderbuffer (a depth texture since FR6), then a full-screen quad tonemaps it to the screen. Follows LearnOpenGL "Framebuffers" and "HDR"; the quad is an ordinary Mesh, so no new vertex buffer code.
- Tonemapping is LearnOpenGL's exposure operator, 1 - exp(-color * exposure), with exposure fixed at 1 until the FR8 slider. Reinhard is simpler but has no exposure control; ACES-style curves look closer to film but are not in LearnOpenGL.
- Gamma follows LearnOpenGL "Gamma Correction": base color and emissive images use GL_SRGB8_ALPHA8 so sampling returns linear values, and the tonemap shader encodes with pow(1 / 2.2). Enabling GL_FRAMEBUFFER_SRGB would use the exact sRGB curve, but whether the macOS window framebuffer supports it is not guaranteed, so the shader does it.
- The HDR framebuffer is rebuilt when the window size changes, only after the zero-size check, so minimizing never creates a 0 x 0 framebuffer.

## FR6: Directional shadow map with PCF

- A 2048 x 2048 depth-only Framebuffer is rendered from the light first, then the forward pass applies 3 x 3 PCF and a slope-scaled bias, following LearnOpenGL "Shadow Mapping". The passes now live in renderer.cpp, in order: shadow, forward, tonemap. Shadows only dim the directional light, not the point lights or ambient. The default bias is 0.007; 0.005 left acne on Sponza's floor at light elevations of 65 degrees and lower.
- Framebuffer takes a FramebufferKind; both kinds use a depth texture, so there is one code path, and DepthOnly sets glDrawBuffer and glReadBuffer to GL_NONE. The border depth of 1.0 makes lookups outside the map read as lit.
- The orthographic light box is fitted to the model's bounding sphere, built from each primitive's POSITION min and max. Fitting to the camera frustum (or cascaded shadows) gives sharper shadows when zoomed in but is a P2 stretch item.
- PCF uses a sampler2D and a loop as in the chapter. A sampler2DShadow with hardware comparison would filter each tap for free, but it is one more GL concept for the same 3 x 3 kernel.
- The shadow pass reuses Model::draw with a shader that discards below alphaCutoff, so plant leaves cast leaf-shaped shadows.

## FR8: ImGui settings panel

- Dear ImGui with its GLFW and OpenGL 3 backends, set up as in the ImGui example_glfw_opengl3 sample. A Ui class creates the context in its constructor and shuts it down in its destructor, like the GL classes. ImGui has no CMake build, so its sources are listed in CMakeLists.txt.
- All editable values sit in one plain RenderSettings struct that main owns, the panel edits, and Renderer::render reads. A settings manager or observer callbacks would add structure for no gain at this size.
- The light direction is two sliders, azimuth and elevation, so it can never be a zero vector or point upward. A free xyz slider would need normalizing and a guard. Color and intensity are separate because a color picker stops at 1 while lighting is HDR.
- At 90 degrees elevation the light looks along world up, which lookAt cannot handle, so the light view switches its up vector to +Z when the direction is nearly vertical.
- Turning shadows off skips the shadow pass entirely instead of only ignoring its result. Sliders use AlwaysClamp so Ctrl+Click input cannot push the point light count past the shader's array of 16. The camera ignores input while ImGui wants the mouse or keyboard.

## FR9: GPU timer per pass

- GpuTimer wraps each pass (shadow, forward, tonemap, UI) in a GL_TIME_ELAPSED query and the panel shows the milliseconds. LearnOpenGL has no timer chapter, so this follows the OpenGL wiki "Query Object" page and the ARB_timer_query spec.
- Two query sets alternate: one is written this frame while last frame's set is read. A result is read only when GL_QUERY_RESULT_AVAILABLE is true; otherwise the pass keeps its previous value, so the CPU never waits on the GPU. A third set or a ring of sets would make missing results rarer, but stale values for a frame are fine for a panel.
- A pass that did not run last frame (shadows off) shows 0, because asking for the result of a query that never began is a GL error.
- CPU frame time is the frame-to-frame time the loop already measures with glfwGetTime, so it includes waiting for vsync. Timing only the CPU submission would need extra timestamps for no use in the acceptance check.

## FR10: Benchmark mode

- `ember model.gltf --bench --frames N --out file.csv [--shadow-size N]` renders from a fixed camera at (0, 2, 0) looking toward +X, halfway along Sponza's nave, so the -X half of the building is behind it. It skips 60 warmup frames, writes one CSV row per frame (CPU frame ms and GPU ms for shadow, forward and tonemap), prints the average and nearest-rank p95 of each column (p50 since FR11), and exits. There is no LearnOpenGL chapter; it applies the PRD's "How to measure" steps.
- The window is 1920 x 1080 with the Retina framebuffer off and vsync off (glfwSwapInterval(0)), and the run stops with an error if the framebuffer is not exactly 1920 x 1080, rather than measuring at the wrong resolution. ImGui is not drawn, so the UI pass is not in the CSV.
- A frame is recorded only when GpuTimer::endFrame reports every result was ready, because a stale result repeats an older frame's value. The run gives up after 10 x N frames past the warmup. Blocking on GL_QUERY_RESULT would record every frame but stall the CPU and change the CPU frame time being measured.
- The CSV header has the GPU from GL_RENDERER, the OS name from a compile-time platform check and the date. The OS version is not included, because getting it needs a different API on each platform.

## FR11: Frustum culling

- Follows the LearnOpenGL guest article "Frustum Culling": six planes built from the camera's position, axes, field of view, near and far, and a box-against-plane test that projects the box's extents onto each plane normal. The article's plane names do not match the sides they cut, so here the planes are an unnamed array of six with normals checked to point inward.
- Each mesh keeps a world-space axis-aligned box computed at load from its POSITION min and max and its node matrix. The article transforms the box every frame to support moving objects; the scene is static, so once is enough.
- Only the forward pass is culled. The shadow pass draws everything, because a mesh behind the camera can still cast a shadow into view. Culling the shadow pass against the light's box would be correct but saves nothing, since that box already contains the whole model.
- Extracting the planes from the projection-view matrix (Gribb and Hartmann) is less code but not the article's method. A bounding sphere test would be simpler still but culls less for Sponza's long, thin meshes.
- Benchmark mode gained --no-cull for E2, p50 next to the average and p95, and CSV header lines for the model, framebuffer size, shadow map size, culling, meshes drawn and frame counts, so each CSV says how it was produced. Meshes drawn is a header line rather than a column because the fixed camera draws the same meshes every frame.
