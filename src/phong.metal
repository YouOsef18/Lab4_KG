#include <metal_stdlib>
using namespace metal;

// Повторяю порядок полей из mesh.hpp и renderer.hpp.
struct Vertex {
    float4 position;
    float4 normal;
};

struct Constants {
    float4x4 viewProjection;
    float4 eye;
    float4 light;
};

struct Varyings {
    float4 clip [[position]];
    float3 world;
    float3 normal;
};

vertex Varyings vertexMain(uint index [[vertex_id]],
                           const device Vertex* vertices [[buffer(0)]],
                           constant Constants& params [[buffer(1)]]) {
    Vertex v = vertices[index];
    Varyings out;
    // Модель уже в мировых координатах. Для освещения оставляю исходную
    // позицию, а для вывода на экран умножаю её на матрицу камеры.
    out.clip = params.viewProjection * v.position;
    out.world = v.position.xyz;
    out.normal = v.normal.xyz;
    return out;
}

fragment float4 fragmentMain(Varyings in [[stage_in]],
                             constant Constants& params [[buffer(1)]]) {
    // После интерполяции нормаль может поменять длину.
    float3 n = normalize(in.normal);
    float3 l = normalize(params.light.xyz);
    float3 v = normalize(params.eye.xyz - in.world);

    // Фонг из прошлой лабы. Вектор l идёт к свету, а на поверхность
    // луч падает в обратном направлении. Поэтому в reflect передаю минус l.
    float diffuse = max(dot(n, l), 0.0f);
    float specular = 0.0f;
    if (diffuse > 0.0f) {
        float3 r = reflect(-l, n);
        specular = pow(max(dot(r, v), 0.0f), 32.0f);
    }

    // Фоновый свет оставляю и в тени. Блик прибавляю отдельно, он белый.
    float3 color = float3(0.055f, 0.56f, 0.91f);
    return float4(color * (0.1f + 0.6f * diffuse) + 0.4f * specular, 1.0f);
}
