#version 410 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec4 aTangent;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;

out vec3 vWorldPosition;
out vec2 vUv;
out mat3 vTbn;
out vec4 vLightSpacePosition;

void main()
{
    vec4 worldPosition = model * vec4(aPosition, 1.0);

    // Inverse transpose keeps normals perpendicular under non-uniform scale.
    vec3 normal = normalize(mat3(transpose(inverse(model))) * aNormal);
    // Tangents lie in the surface, so they transform with the model matrix itself.
    vec3 tangent = normalize(mat3(model) * aTangent.xyz);
    // Gram-Schmidt again, since the two transforms can leave them slightly off perpendicular.
    tangent = normalize(tangent - dot(tangent, normal) * normal);
    vec3 bitangent = cross(normal, tangent) * aTangent.w;

    vWorldPosition = worldPosition.xyz;
    vUv = aUv;
    vTbn = mat3(tangent, bitangent, normal);
    vLightSpacePosition = lightSpaceMatrix * worldPosition;
    gl_Position = projection * view * worldPosition;
}
