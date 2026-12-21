#version 410 core

layout(location = 0) in vec3 aPosition;
layout(location = 2) in vec2 aUv;

uniform mat4 model;
uniform mat4 lightSpaceMatrix;

out vec2 vUv;

void main()
{
    vUv = aUv;
    gl_Position = lightSpaceMatrix * model * vec4(aPosition, 1.0);
}
