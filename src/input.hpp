#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <chrono>
#include <thread>

class InputDevice {
    // Тут запоминаю нажатия до конца кадра. Иначе можно успеть
    // нажать и отпустить клавишу, пока разбирается очередь событий.
    std::array<bool, SDL_SCANCODE_COUNT> pressed{};

public:
    void onKeyDown(SDL_Scancode key) {
        if (key > SDL_SCANCODE_UNKNOWN && key < SDL_SCANCODE_COUNT)
            pressed[key] = true;
    }

    bool wasPressed(SDL_Scancode key) const { return pressed[key]; }
    void reset() { pressed.fill(false); }
};

class Timer {
    using Clock = std::chrono::steady_clock;
    Clock::time_point start;

public:
    void startFrame() { start = Clock::now(); }

    void waitForFrame() {
        // Время на рисование уже потрачено. Жду только остаток до следующего кадра.
        std::this_thread::sleep_until(start + std::chrono::microseconds(1000000 / 60));
    }
};
