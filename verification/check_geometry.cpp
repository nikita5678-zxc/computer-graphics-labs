#include "sphere.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <map>
#include <stdexcept>

int main() {
    std::vector<sphere::Vertex> vertices;
    std::vector<uint32_t> indices;
    sphere::generate(vertices, indices);
    auto require = [](bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    };
    require(vertices.size() == 99, "Unexpected vertex count");
    require(indices.size() == 420, "Unexpected index count");
    std::vector<uint32_t> canonical(vertices.size());
    for (uint32_t row = 0; row <= sphere::stacks; ++row) {
        for (uint32_t column = 0; column <= sphere::sectors; ++column) {
            const uint32_t index = row * (sphere::sectors + 1) + column;
            canonical[index] = row == 0 ? 0 : (row == sphere::stacks ? 1 :
                2 + (row - 1) * sphere::sectors + column % sphere::sectors);
            const auto& vertex = vertices[index];
            require(std::abs(glm::length(vertex.position) - 0.5f) < 1e-5f, "Invalid radius");
            require(std::abs(glm::length(vertex.normal) - 1.0f) < 1e-5f, "Invalid normal");
            require(glm::dot(vertex.normal, vertex.position) > 0, "Inward vertex normal");
            require(vertex.uv.x >= 0 && vertex.uv.x <= 1 && vertex.uv.y >= 0 && vertex.uv.y <= 1,
                    "UV out of range");
        }
        const auto& first = vertices[row * (sphere::sectors + 1)];
        const auto& last = vertices[row * (sphere::sectors + 1) + sphere::sectors];
        require(glm::length(first.position - last.position) < 1e-6f, "Open seam");
        require(first.uv.x == 0 && last.uv.x == 1, "Invalid texture seam");
    }
    std::map<std::array<uint32_t, 2>, int> edgeUses;
    for (size_t i = 0; i < indices.size(); i += 3) {
        const auto a = indices[i], b = indices[i + 1], c = indices[i + 2];
        require(a < vertices.size() && b < vertices.size() && c < vertices.size(), "Index out of range");
        const auto cross = glm::cross(vertices[b].position - vertices[a].position,
                                      vertices[c].position - vertices[a].position);
        require(glm::length(cross) > 1e-6f, "Zero-area triangle");
        require(glm::dot(cross, vertices[a].position + vertices[b].position + vertices[c].position) > 0,
                "Inward triangle winding");
        const float u0 = vertices[a].uv.x, u1 = vertices[b].uv.x, u2 = vertices[c].uv.x;
        require(std::max({u0, u1, u2}) - std::min({u0, u1, u2}) <= 0.10001f, "Triangle crosses UV seam");
        for (auto edge : {std::array{canonical[a], canonical[b]}, std::array{canonical[b], canonical[c]},
                           std::array{canonical[c], canonical[a]}}) {
            if (edge[0] > edge[1]) std::swap(edge[0], edge[1]);
            ++edgeUses[edge];
        }
    }
    for (const auto& [edge, uses] : edgeUses) require(uses == 2, "Non-manifold mesh edge");
    std::cout << "PASS: 99 vertices, 140 triangles, closed outward mesh, unit normals, continuous UV seam\n";
}
