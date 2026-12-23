#version 450

layout(location = 0) in vec3 position;
layout(set = 0, binding = 0, std140) uniform Matrices {
    mat4 model;
    mat4 view;
    mat4 projection;
} matrices;

void main() {
    gl_Position = matrices.projection * matrices.view * matrices.model * vec4(position, 1.0);
}
