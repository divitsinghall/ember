#version 410 core

const float PI = 3.14159265359;
const int MAX_POINT_LIGHTS = 16;

struct PointLight {
    vec3 position;
    vec3 color;
};

in vec3 vWorldPosition;
in vec2 vUv;
in mat3 vTbn;
in vec4 vLightSpacePosition;

uniform sampler2D baseColorTexture;
uniform sampler2D metallicRoughnessTexture;
uniform sampler2D normalTexture;
uniform sampler2D occlusionTexture;
uniform sampler2D emissiveTexture;
uniform vec4 baseColorFactor;
uniform float metallicFactor;
uniform float roughnessFactor;
uniform vec3 emissiveFactor;
uniform float alphaCutoff;
uniform bool doubleSided;

uniform vec3 cameraPosition;
uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int pointLightCount;
uniform bool shadowsEnabled;
uniform sampler2D shadowMap;
uniform float shadowBias;

out vec4 fragColor;

// 3 x 3 PCF from LearnOpenGL "Shadow Mapping". Returns 0 when fully lit and 1 when fully in shadow.
float shadowAmount(vec3 normal, vec3 l)
{
    // The light uses an orthographic projection, so w is 1 and xyz is already in normalized device coordinates.
    vec3 projected = vLightSpacePosition.xyz * 0.5 + 0.5;
    // Nothing beyond the light's far plane was rendered into the map, so count it as lit.
    if (projected.z > 1.0) {
        return 0.0;
    }

    // Surfaces at grazing angles to the light cover more depth per texel, so they need a larger bias to avoid acne.
    float bias = max(shadowBias * (1.0 - dot(normal, l)), shadowBias * 0.1);
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));

    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float closestDepth = texture(shadowMap, projected.xy + vec2(x, y) * texelSize).r;
            if (projected.z - bias > closestDepth) {
                shadow += 1.0;
            }
        }
    }
    return shadow / 9.0;
}

float distributionGgx(vec3 n, vec3 h, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float nDotH = max(dot(n, h), 0.0);
    float denominator = nDotH * nDotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * denominator * denominator);
}

float geometrySchlickGgx(float nDotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return nDotV / (nDotV * (1.0 - k) + k);
}

float geometrySmith(vec3 n, vec3 v, vec3 l, float roughness)
{
    float viewTerm = geometrySchlickGgx(max(dot(n, v), 0.0), roughness);
    float lightTerm = geometrySchlickGgx(max(dot(n, l), 0.0), roughness);
    return viewTerm * lightTerm;
}

vec3 fresnelSchlick(float cosTheta, vec3 f0)
{
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// Light reflected toward the viewer from one light arriving along l with the given radiance.
vec3 shade(vec3 n, vec3 v, vec3 l, vec3 radiance, vec3 albedo, float metallic, float roughness, vec3 f0)
{
    vec3 h = normalize(v + l);
    float nDotL = max(dot(n, l), 0.0);
    float nDotV = max(dot(n, v), 0.0);

    float ndf = distributionGgx(n, h, roughness);
    float g = geometrySmith(n, v, l, roughness);
    vec3 f = fresnelSchlick(max(dot(h, v), 0.0), f0);
    // The small constant avoids dividing by zero at grazing angles.
    vec3 specular = ndf * g * f / (4.0 * nDotV * nDotL + 0.0001);

    // Light that is not reflected is refracted; metals absorb it, so they have no diffuse part.
    vec3 kD = (vec3(1.0) - f) * (1.0 - metallic);
    return (kD * albedo / PI + specular) * radiance * nDotL;
}

void main()
{
    vec4 baseColor = texture(baseColorTexture, vUv) * baseColorFactor;
    if (baseColor.a < alphaCutoff) {
        discard;
    }
    vec3 albedo = baseColor.rgb;

    // glTF stores roughness in the green channel and metallic in the blue channel.
    vec4 metallicRoughness = texture(metallicRoughnessTexture, vUv);
    float roughness = metallicRoughness.g * roughnessFactor;
    float metallic = metallicRoughness.b * metallicFactor;
    float occlusion = texture(occlusionTexture, vUv).r;
    vec3 emissive = texture(emissiveTexture, vUv).rgb * emissiveFactor;

    vec3 tangentNormal = texture(normalTexture, vUv).rgb * 2.0 - 1.0;
    vec3 n = normalize(vTbn * tangentNormal);
    // The glTF spec lights the back of a double-sided surface as if it faced the viewer.
    if (doubleSided && !gl_FrontFacing) {
        n = -n;
    }
    vec3 v = normalize(cameraPosition - vWorldPosition);

    // Non-metals reflect about 4% head-on; metals tint the reflection with their albedo.
    vec3 f0 = mix(vec3(0.04), albedo, metallic);

    // The bias uses the surface normal, not the normal-mapped one, because the shadow map only knows the geometry.
    float shadow = 0.0;
    if (shadowsEnabled) {
        shadow = shadowAmount(normalize(vTbn[2]), -lightDirection);
    }
    vec3 color = shade(n, v, -lightDirection, lightColor, albedo, metallic, roughness, f0) * (1.0 - shadow);
    for (int i = 0; i < pointLightCount; ++i) {
        vec3 toLight = pointLights[i].position - vWorldPosition;
        float lightDistance = length(toLight);
        vec3 radiance = pointLights[i].color / (lightDistance * lightDistance);
        color += shade(n, v, toLight / lightDistance, radiance, albedo, metallic, roughness, f0);
    }

    vec3 ambient = vec3(0.03) * albedo * occlusion;
    fragColor = vec4(ambient + color + emissive, 1.0);
}
