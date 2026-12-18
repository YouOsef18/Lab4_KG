#include "window.hpp"
#include <stdexcept>

Window::Window() {
    window = SDL_CreateWindow("Lab4_KG", 960, 600, SDL_WINDOW_METAL | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) throw std::runtime_error(SDL_GetError());

    //Область окна с которой будет работать Metal
    view = SDL_Metal_CreateView(window);
    if (!view || !layer()) {
        // Если конструктор не закончил работу, окно надо освободить здесь.
        std::runtime_error error(SDL_GetError());
        if (view) SDL_Metal_DestroyView(view);
        SDL_DestroyWindow(window);
        throw error;
    }
}

Window::~Window() {
    SDL_Metal_DestroyView(view);
    SDL_DestroyWindow(window);
}

CA::MetalLayer* Window::layer() const {
    // Слой уже создала SDL, здесь просто получаю указатель на него
    return static_cast<CA::MetalLayer*>(SDL_Metal_GetLayer(view));
}

void Window::handle(const SDL_Event& event, InputDevice& input) {
    // Сюда попадает по одному событию из очереди.
    switch (event.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            open = false;
            break;
        case SDL_EVENT_KEY_DOWN:
            if (!event.key.repeat) input.onKeyDown(event.key.scancode);
            break;
    }
}
