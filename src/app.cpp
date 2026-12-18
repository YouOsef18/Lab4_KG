#include "window.hpp"
#include "renderer.hpp"
#include <iostream>
#include <stdexcept>

class Application {
    Window window;
    InputDevice input;
    Timer timer;
    Renderer renderer;

public:
    explicit Application(const char* path) : renderer(window.layer()) {
        // Как в прошлой лабе, путь к obj из аргументов программы
        // Если ничего не передал, строbv куб прямо в коде
        if (path)
            renderer.setMesh(loadObj(path), {0, 0, 3.2f});
        else
            renderer.setMesh(makeCube(), {2.6f, 1.55f, 4.1f});
    }

    void run() {
        while (window.open) {
            timer.startFrame();
            // Временные объекты Metal освобождаются в конце этого кадра.
            auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
            input.reset();
            SDL_Event event;
            while (SDL_PollEvent(&event))
                window.handle(event, input);

            if (!window.open || input.wasPressed(SDL_SCANCODE_ESCAPE)) break;
            renderer.draw();
            timer.waitForFrame();
        }
    }
};

int main(int argc, char** argv) {
    //Для освобождения временных объектов в графике
    auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    //Инициализируем видеоподсистему SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }

    int result = 0;
    try {
        Application app(argc > 1 ? argv[1] : nullptr);
        app.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; //Тектовое описание ошибки
        result = 1;
    }
    // Сначала должен вызваться деструктор окна, потом уже можно закрывать SDL
    SDL_Quit();
    return result;
}
