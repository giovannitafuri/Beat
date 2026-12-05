#include "Input.h"
#include "BeatAssert.h"

InputState CurrentInput = {false, false, false, false, false, false};

void input_update() {
    int numkeys;
    const bool* state = SDL_GetKeyboardState(&numkeys);
    ASSERT(state != nullptr, "SDL_GetKeyboardState failed");
    
    // Support for WASD and arrows
    CurrentInput.up = state[SDL_SCANCODE_W] || state[SDL_SCANCODE_UP];
    CurrentInput.down = state[SDL_SCANCODE_S] || state[SDL_SCANCODE_DOWN];
    CurrentInput.left = state[SDL_SCANCODE_A] || state[SDL_SCANCODE_LEFT];
    CurrentInput.right = state[SDL_SCANCODE_D] || state[SDL_SCANCODE_RIGHT];

    static bool prev_space = false;
    bool current_space = state[SDL_SCANCODE_SPACE];
    if (current_space && !prev_space) {
        CurrentInput.shoot = true;
    }
    CurrentInput.shoot_held = current_space;
    prev_space = current_space;
}
