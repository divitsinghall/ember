#version 410 core

in vec3 vNormal;
in vec2 vUv;

uniform sampler2D baseColorTexture;
uniform vec3 lightDirection;
uniform vec3 lightColor;

out vec4 fragColor;

void main()
{
    vec3 baseColor = texture(baseColorTexture, vUv).rgb;
    vec3 normal = normalize(vNormal);
    float diffuse = max(dot(normal, -lightDirection), 0.0);
    vec3 ambient = vec3(0.15);
    fragColor = vec4(baseColor * (ambient + diffuse * lightColor), 1.0);
}
