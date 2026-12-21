#version 410 core

in vec2 vUv;

uniform sampler2D hdrTexture;
uniform float exposure;

out vec4 fragColor;

void main()
{
    vec3 hdr = texture(hdrTexture, vUv).rgb;
    // Exposure tonemapping from LearnOpenGL "HDR": any brightness maps into [0, 1) without a hard clip.
    vec3 mapped = vec3(1.0) - exp(-hdr * exposure);
    // The screen expects gamma-encoded values, so encode the linear result with gamma 2.2.
    fragColor = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
