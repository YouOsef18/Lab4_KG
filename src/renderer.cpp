// Эти макросы нужны только в одном cpp, иначе получится несколько реализаций.
#define NS_PRIVATE_IMPLEMENTATION
#define CA_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#include <Foundation/Foundation.hpp>
#include "renderer.hpp"
#include "camera.hpp"
#include <SDL3/SDL_filesystem.h>
#include <fstream>
#include <stdexcept>
#include <string>

Renderer::Renderer(CA::MetalLayer* layer) : layer(layer) {
    // Через device создаём буферы, а через очередь отправляю команды на GPU
    device = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
    if (!device) throw std::runtime_error("Metal недоступен");
    queue = NS::TransferPtr(device->newCommandQueue());
    if (!queue) throw std::runtime_error("Не удалось создать очередь команд");

    layer->setDevice(device.get());
    layer->setPixelFormat(MTL::PixelFormatBGRA8Unorm_sRGB);
    createPipeline();
}

void Renderer::createPipeline() {
    // Путь беру от программы, потому что из VS Code рабочая папка может быть другой.
    const char* folder = SDL_GetBasePath();
    if (!folder) throw std::runtime_error("Не удалось найти папку программы");
    std::ifstream file(std::string(folder) + "phong.metal");
    if (!file) throw std::runtime_error("Не найден phong.metal");
    //Строка с исходным кодом phong.metal
    std::string source(std::istreambuf_iterator<char>(file), {});

    // Компилирую при запуске. Из полученной библиотеки беру обе функции по имени
    NS::Error* error = nullptr;
    //Преобразуем строку.c_str в объект Foundation
    auto code = NS::String::string(source.c_str(), NS::UTF8StringEncoding);
    //Передаём данные о шейдере графическому процессору
    auto library = NS::TransferPtr(device->newLibrary(code, nullptr, &error));
    //Выводит ошибку переводя её в стркоу понимаемую C++
    if (!library) throw std::runtime_error(error->localizedDescription()->utf8String());

    //Создание графического конвейера

    //Задаём вершинную и фрагментную функции
    auto vertex = NS::TransferPtr(library->newFunction(NS::String::string("vertexMain", NS::UTF8StringEncoding)));
    auto fragment = NS::TransferPtr(library->newFunction(NS::String::string("fragmentMain", NS::UTF8StringEncoding)));
    if (!vertex || !fragment) throw std::runtime_error("Не найдены функции шейдера");

    // В PSO форматы цвета и глубины должны совпасть с теми, что у текстур кадра
    auto desc = NS::TransferPtr(MTL::RenderPipelineDescriptor::alloc()->init());
    desc->setVertexFunction(vertex.get());
    desc->setFragmentFunction(fragment.get());
    //	В каком формате конвейер будет записывать результат отрисовки
    desc->colorAttachments()->object(0)->setPixelFormat(layer->pixelFormat());
    desc->setDepthAttachmentPixelFormat(MTL::PixelFormatDepth32Float);
    pipeline = NS::TransferPtr(device->newRenderPipelineState(desc.get(), &error));
    if (!pipeline) throw std::runtime_error(error->localizedDescription()->utf8String());


    // Чем ближе точка к камере, тем меньше глубина. Знак z здесь не меняю
    //Аналог Z-буффера
    auto test = NS::TransferPtr(MTL::DepthStencilDescriptor::alloc()->init());
    test->setDepthCompareFunction(MTL::CompareFunctionLess);
    test->setDepthWriteEnabled(true);
    //Правила записиси глубины
    depthState = NS::TransferPtr(device->newDepthStencilState(test.get()));
    if (!depthState) throw std::runtime_error("Не удалось настроить проверку глубины");
}

void Renderer::resizeDepth(size_t width, size_t height) {
    // На Retina размер кадра в пикселях может отличаться от размера окна.
    if (depth && depth->width() == width && depth->height() == height) return;
    auto desc = MTL::TextureDescriptor::texture2DDescriptor(
        MTL::PixelFormatDepth32Float, width, height, false);
    desc->setStorageMode(MTL::StorageModePrivate);
    desc->setUsage(MTL::TextureUsageRenderTarget);
    //Память в которой харнятся значения глубины
    depth = NS::TransferPtr(device->newTexture(desc));
    if (!depth) throw std::runtime_error("Не удалось создать буфер глубины");
}

//Создаём буфферы вершин, индексов и константный
void Renderer::setMesh(const Mesh& mesh, glm::vec3 eye) {
    // В newBuffer размер нужен в байтах, для draw нужен сам счётчик индексов
    indexCount = mesh.indices.size();
    vertices = NS::TransferPtr(device->newBuffer(mesh.vertices.data(),
        mesh.vertices.size() * sizeof(Vertex), MTL::ResourceStorageModeShared));
    indices = NS::TransferPtr(device->newBuffer(mesh.indices.data(),
        indexCount * sizeof(uint32_t), MTL::ResourceStorageModeShared));

    // Камера и свет неподвижны, поэтому буфер констант заполняю один раз
    auto size = layer->drawableSize();
    Camera camera(eye, {0, 0, 0}, 45.0f, float(size.width / size.height));
    Constants params{camera.viewProjection(), {eye, 1}, {-0.65f, 0.12f, 1, 0}};
    constants = NS::TransferPtr(device->newBuffer(&params, sizeof(params), MTL::ResourceStorageModeShared));
    if (!vertices || !indices || !constants) throw std::runtime_error("Не удалось создать буферы");
}

void Renderer::draw() {
    auto drawable = layer->nextDrawable();
    if (!drawable) return;
    auto target = drawable->texture();
    resizeDepth(target->width(), target->height());

    // До отрисовки треугольников заливаю фон и сбрасываю глубину на дальнюю
    auto pass = MTL::RenderPassDescriptor::renderPassDescriptor();
    auto color = pass->colorAttachments()->object(0);
    color->setTexture(target);
    color->setLoadAction(MTL::LoadActionClear);
    color->setClearColor(MTL::ClearColor::Make(0.018, 0.033, 0.065, 1));
    color->setStoreAction(MTL::StoreActionStore);
    pass->depthAttachment()->setTexture(depth.get());
    pass->depthAttachment()->setLoadAction(MTL::LoadActionClear);
    pass->depthAttachment()->setClearDepth(1.0);

    //Не сохраняем итоговые значения глубины т.к при движении они могут меняться
    pass->depthAttachment()->setStoreAction(MTL::StoreActionDontCare);

    auto commands = queue->commandBuffer();
    if (!commands) throw std::runtime_error("Нет буфера команд");
    auto encoder = commands->renderCommandEncoder(pass);
    if (!encoder) throw std::runtime_error("Не удалось начать отрисовку");
    encoder->setRenderPipelineState(pipeline.get());
    encoder->setDepthStencilState(depthState.get());

    // Последний аргумент должен совпадать с номером buffer в шейдере
    // Константы нужны обеим стадиям, поэтому привязываю их к каждой отдельно
    encoder->setVertexBuffer(vertices.get(), 0, 0);
    encoder->setVertexBuffer(constants.get(), 0, 1);
    encoder->setFragmentBuffer(constants.get(), 0, 1);
    encoder->drawIndexedPrimitives(MTL::PrimitiveTypeTriangle, indexCount,
                                   MTL::IndexTypeUInt32, indices.get(), 0);
    encoder->endEncoding();

    // Сначала заказываю показ готового кадра, потом отправляю команды
    commands->presentDrawable(drawable);
    commands->commit();
}
