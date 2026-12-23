#pragma once

#include <glm/glm.hpp>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sphere {

struct Vertex {
    glm::vec3 position, normal;
    glm::vec2 uv;
};

constexpr uint32_t sectors = 10;
constexpr uint32_t stacks = 8;
constexpr uint32_t vertexCount = (stacks + 1) * (sectors + 1); 
constexpr uint32_t indexCount = 6 * sectors * (stacks - 1);   

inline void generate(std::vector<Vertex>& vertices, std::vector<uint32_t>& indices) {
    constexpr float pi = 3.14159265358979323846f;
    constexpr float radius = 0.5f;
    vertices.clear();
    indices.clear();
    vertices.reserve(vertexCount);
    indices.reserve(indexCount);

    for (uint32_t row = 0; row <= stacks; ++row) {
        const float v = float(row) / stacks;
        const float latitude = pi * v;
        for (uint32_t column = 0; column <= sectors; ++column) {
            const float u = float(column) / sectors;
            const float longitude = column == sectors ? 0.0f : 2.0f * pi * u;
            glm::vec3 normal{std::sin(latitude) * std::cos(longitude),
                             std::cos(latitude),
                             std::sin(latitude) * std::sin(longitude)};
            if (row == 0) normal = {0, 1, 0};
            if (row == stacks) normal = {0, -1, 0};
            vertices.push_back({radius * normal, normal, {u, v}});
        }
    }

    for (uint32_t row = 0; row < stacks; ++row) {
        for (uint32_t column = 0; column < sectors; ++column) {
            const uint32_t a = row * (sectors + 1) + column;
            const uint32_t b = a + sectors + 1;
            if (row > 0) indices.insert(indices.end(), {a, a + 1, b});
            if (row + 1 < stacks) indices.insert(indices.end(), {a + 1, b + 1, b});
        }
    }
}

} 
