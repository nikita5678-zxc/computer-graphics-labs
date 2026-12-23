#version 450
#extension GL_GOOGLE_include_directive : require
#include "uniforms.glsl"

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 0) out vec4 color;
layout(location = 2) in vec2 texCoord;
layout(set=1, binding=1) uniform sampler2D albedoTexture;
layout(set=1, binding=2) uniform sampler2D specularTexture;
layout(set=1, binding=3) uniform sampler2D emissiveTexture;
layout(push_constant) uniform Effects {
    float time, glow;
    int animate, highlights;
} fx;

layout(location=4) flat in vec4 marker;

vec3 N, V, base, gloss;

vec3 blinnPhong(vec3 L, vec4 light) {
    float diffuse = max(dot(N,L), 0.0);
    vec3 H = (L+V) * inversesqrt(max(dot(L+V,L+V), 1e-8));
    float highlight = diffuse > 0 ? pow(max(dot(N,H),0.0), model.specularShininess.w) : 0;
    return (base * diffuse + gloss * highlight) * light.rgb * light.w;
}

void main() {
    if (marker.a > 0) { color = marker; return; }
    N = normalize(worldNormal);
    V = normalize(scene.cameraPosition.xyz - worldPosition);
    base = model.albedo.rgb;
    gloss = model.specularShininess.rgb;
    vec3 emission = vec3(0);
    base = texture(albedoTexture, texCoord).rgb;
    if (fx.animate != 0) {
        vec2 shift = vec2(0.06 * fx.time, 0.05 * sin(fx.time));
        vec3 layer = texture(albedoTexture, texCoord * 2.0 + shift).rgb;
        base = mix(base, layer, 0.38) * (0.85 + 0.3 * sin(fx.time + texCoord.y * 12));
    }
    // Mosaic uses the original uniform highlight. Other materials use a map.
    if (fx.highlights != 2) gloss *= texture(specularTexture, texCoord).rgb * float(fx.highlights);
    emission = fx.glow * texture(emissiveTexture, texCoord).rgb;
    float sun = 1, spot = 1;
    vec3 result = base * scene.ambientColorIntensity.rgb * scene.ambientColorIntensity.w;
    result += sun * blinnPhong(scene.toLight.xyz, scene.lightColorIntensity);
    for (uint i=0; i<scene.counts.x; ++i) {
        vec3 delta = points[i].position.xyz - worldPosition;
        float r2 = max(dot(delta,delta), 0.0001);
        result += blinnPhong(delta * inversesqrt(r2), points[i].colorPower) / r2;
    }
    for (uint i=0; i<scene.counts.y; ++i) {
        Light lamp = spots[i];
        vec3 delta = lamp.position.xyz - worldPosition;
        float r2 = max(dot(delta,delta), 0.0001);
        vec3 L = delta * inversesqrt(r2);
        float cone = smoothstep(lamp.outer.x, lamp.axisInner.w, dot(-L, lamp.axisInner.xyz));
        result += (i == 0 ? spot : 1) * cone * blinnPhong(L, lamp.colorPower) / r2;
    }
    color = vec4(result + emission, 1);
}
