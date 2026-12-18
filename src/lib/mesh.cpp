#include "mesh.hpp"
#include <tiny_obj_loader.h>
#include <stdexcept>
#include <string>

// У соседних граней общий угол, но разные нормали
// Поэтому для каждой грани добавляю свои вершины
static void addFace(Mesh& cube, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
    uint32_t start = static_cast<uint32_t>(cube.vertices.size()); //Индекс вершины соотвествует 32 битам для Metal
    glm::vec4 normal(glm::normalize(glm::cross(b - a, c - a)), 0);
    for (auto point : {a, b, c, d})
        cube.vertices.push_back({{point, 1}, normal});

    // Разрезаем квадрат по диагонали AC
    for (uint32_t corner : {0, 1, 2, 0, 2, 3})
        cube.indices.push_back(start + corner);
}

Mesh makeCube() {
    Mesh cube;
    // Обходим грани против часовой стрелки, чтобы нормали смотрели наружу
    addFace(cube, {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}); // передняя
    addFace(cube, { 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}); // задняя
    addFace(cube, { 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}); // правая
    addFace(cube, {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}); // левая
    addFace(cube, {-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1}); // верхняя
    addFace(cube, {-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}); // нижняя
    return cube;
}

Mesh loadObj(const char* path) {
    // Последний аргумент у LoadObj включает разбивку граней на треугольники.
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string err;
    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &err, path, nullptr, true))
        throw std::runtime_error(std::string(path) + " " + err);

    Mesh result;
    for (const auto& shape : shapes) {
        const auto& indices = shape.mesh.indices;
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            Vertex tri[3]{};
            bool hasNormals = true;
            for (int j = 0; j < 3; ++j) {
                // В obj у точки и её нормали могут быть разные индексы.
                auto index = indices[i + j];
                size_t v = size_t(index.vertex_index) * 3;
                tri[j].position = {attrib.vertices.at(v), attrib.vertices.at(v+1),
                                   attrib.vertices.at(v+2), 1};
                if (index.normal_index >= 0) {
                    size_t n = size_t(index.normal_index) * 3;
                    tri[j].normal = {attrib.normals.at(n), attrib.normals.at(n+1),
                                     attrib.normals.at(n+2), 0};
                } else {
                    hasNormals = false;
                }
            }

            // Если нормалей в файле нет, считаю общую для всей грани.
            if (!hasNormals) {
                glm::vec3 ab = tri[1].position - tri[0].position;
                glm::vec3 ac = tri[2].position - tri[0].position;
                glm::vec3 normal = glm::cross(ab, ac);
                if (glm::length(normal) < 1e-8f) continue;
                for (auto& vertex : tri)
                    vertex.normal = {glm::normalize(normal), 0};
            }
            for (auto& vertex : tri) {
                result.indices.push_back(static_cast<uint32_t>(result.vertices.size()));
                result.vertices.push_back(vertex);
            }
        }
    }
    if (result.vertices.empty())
        throw std::runtime_error(std::string("Нет треугольников в ") + path);
    return result;
}
