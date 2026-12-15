#include "camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

Camera::Camera(glm::vec3 eye, glm::vec3 target, float fovDegrees, float aspect,
               float nearPlane, float farPlane)
    : eye(eye), target(target), fov(fovDegrees), aspect(aspect),
      nearPlane(nearPlane), farPlane(farPlane) {}

glm::mat4 Camera::view() const {
    // После lookAt камера в начале координат и смотрит вдоль минус Z.
    return glm::lookAt(eye, target, up);
}

glm::mat4 Camera::projection() const {
    // В камере храню градусы, а perspective ждёт радианы.
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}
