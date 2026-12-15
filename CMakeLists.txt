cmake_minimum_required(VERSION 3.20)
project(Lab4_KG LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# SDL беру из архива, чтобы при сборке ничего не скачивать.
include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_EXAMPLES OFF)
set(SDL_TESTS OFF)
FetchContent_Declare(SDL3
    URL "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3-3.4.22.tar.gz"
    URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
)
FetchContent_MakeAvailable(SDL3)

add_executable(Lab4_KG
    src/app.cpp
    src/window.cpp
    src/renderer.cpp
    src/lib/camera.cpp
    src/lib/mesh.cpp
    third_party/tiny_obj_loader/tiny_obj_loader_impl.cpp
)

target_include_directories(Lab4_KG PRIVATE src/lib)
target_include_directories(Lab4_KG SYSTEM PRIVATE
    third_party/glm third_party/metal-cpp third_party/tiny_obj_loader)

# У Metal глубина после деления на w идёт от нуля до единицы.
target_compile_definitions(Lab4_KG PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)
target_link_libraries(Lab4_KG PRIVATE SDL3::SDL3-static
    "-framework Foundation" "-framework QuartzCore" "-framework Metal")

# Шейдер читаю при запуске из папки с программой.
add_custom_target(shader
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/src/phong.metal" "$<TARGET_FILE_DIR:Lab4_KG>/phong.metal"
    VERBATIM)
add_dependencies(Lab4_KG shader)
