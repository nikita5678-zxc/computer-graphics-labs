#version 450
#extension GL_GOOGLE_include_directive : require
#include "uniforms.glsl"

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) in vec2 uv;
layout(location = 2) out vec2 texCoord;
layout(location = 3) out vec4 lightClipPosition;

layout(location=4) flat out vec4 marker;

void main() {
    marker = vec4(0);
    if (gl_InstanceIndex > 0) {
        uint i = uint(gl_InstanceIndex - 1);
        Light lamp;
        if (i < scene.counts.x) lamp = points[i];
        else lamp = spots[i - scene.counts.x];
        gl_Position = scene.viewProjection * vec4(lamp.position.xyz + 0.14 * position, 1);
        marker = vec4(lamp.colorPower.rgb, 1);
        return;
    }
    vec4 world = model.transform * vec4(position, 1.0);
    worldPosition = world.xyz;
    worldNormal = transpose(inverse(mat3(model.transform))) * normal;
    gl_Position = scene.viewProjection * world;
    texCoord = uv;
    lightClipPosition = scene.lightViewProjection * world;
}
