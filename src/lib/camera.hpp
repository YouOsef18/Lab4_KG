#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    Camera(glm::vec3 eye, glm::vec3 target, float fovDegrees, float aspect,
           float nearPlane = 0.1f, float farPlane = 100.0f);

    glm::mat4 view() const;
    glm::mat4 projection() const;

    // В GLM матрица справа срабатывает первой. Сначала вид, потом проекция.
    glm::mat4 viewProjection() const { return projection() * view(); }

    glm::vec3 eye;     // Где стоит камера
    glm::vec3 target;  // Куда смотрит
    glm::vec3 up = {0, 1, 0};
    float fov;         // Угол обзора в градусах
    float aspect;      // Ширина окна, делённая на высоту
    float nearPlane;
    float farPlane;
};
