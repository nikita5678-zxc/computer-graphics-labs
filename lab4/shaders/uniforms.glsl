layout(set = 0, binding = 0, std140) uniform Scene {
    mat4 viewProjection;
    mat4 lightViewProjection;
    vec4 cameraPosition;
    vec4 toLight;
    vec4 lightColorIntensity;
    vec4 ambientColorIntensity;
    uvec4 counts; // points, spots, shadow from first spot, reserved
} scene;

struct Light {
    vec4 position;
    vec4 colorPower;
    vec4 axisInner;
    vec4 outer;
};
layout(set=0, binding=1, std430) readonly buffer Points { Light points[]; };
layout(set=0, binding=2, std430) readonly buffer Spots  { Light spots[]; };

layout(set = 1, binding = 0, std140) uniform Model {
    mat4 transform;
    vec4 albedo;
    vec4 specularShininess;
} model;
