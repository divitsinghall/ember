#version 410 core

in vec2 vUv;

uniform sampler2D baseColorTexture;
uniform vec4 baseColorFactor;
uniform float alphaCutoff;

void main()
{
    // Depth is written without a color output; the alpha test keeps cut-out leaves from casting solid shadows.
    float alpha = texture(baseColorTexture, vUv).a * baseColorFactor.a;
    if (alpha < alphaCutoff) {
        discard;
    }
}
