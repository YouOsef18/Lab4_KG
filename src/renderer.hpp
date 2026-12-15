#pragma once
#include "mesh.hpp"
#include <Metal/Metal.hpp>
#include <QuartzCore/QuartzCore.hpp>

// Эти же поля есть в phong.metal. Для векторов беру vec4, чтобы
// размер и выравнивание в буфере совпали с float4 в шейдере.
struct Constants {
    glm::mat4 viewProjection;
    glm::vec4 eye;
    glm::vec4 light;
};
static_assert(sizeof(Constants) == 96);

class Renderer {
    CA::MetalLayer* layer; // Этот слой уже есть у окна.
    NS::SharedPtr<MTL::Device> device;
    NS::SharedPtr<MTL::CommandQueue> queue;
    NS::SharedPtr<MTL::RenderPipelineState> pipeline;
    NS::SharedPtr<MTL::DepthStencilState> depthState;
    NS::SharedPtr<MTL::Texture> depth;

    // Вершины, порядок обхода и общие параметры для шейдеров.
    NS::SharedPtr<MTL::Buffer> vertices;
    NS::SharedPtr<MTL::Buffer> indices;
    NS::SharedPtr<MTL::Buffer> constants;
    size_t indexCount = 0;

    void createPipeline();
    void resizeDepth(size_t width, size_t height);

public:
    explicit Renderer(CA::MetalLayer* layer);
    void setMesh(const Mesh& mesh, glm::vec3 eye);
    void draw();
};
