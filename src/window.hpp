#pragma once
#include "input.hpp"
#include <SDL3/SDL_metal.h>
#include <QuartzCore/QuartzCore.hpp>

class Window {
    SDL_Window* window;
    SDL_MetalView view; // Область окна, куда Metal выводит кадр.

public:
    Window();
    ~Window();
    // Если скопировать окно, оба деструктора попытаются его закрыть.
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool open = true;
    CA::MetalLayer* layer() const;
    void handle(const SDL_Event& event, InputDevice& input);
};
