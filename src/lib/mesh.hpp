#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <cstdint>

// В шейдере поля должны идти в таком же порядке.
struct Vertex {
    glm::vec4 position;
    glm::vec4 normal;
};
static_assert(sizeof(Vertex) == 32);

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices; // По этим индексам собираются треугольники.
};

Mesh makeCube();
Mesh loadObj(const char* path);
