#pragma once

#include "qwst_pad.hpp"
#include "doomkeys.h"

namespace presto {
enum class PadMode { Game, Menu, Prompt };

class PadKeys {
    struct Binding { PadButton button; int game, menu, prompt; };
    static constexpr Binding bindings[] = {
        {Up, KEY_UPARROW, KEY_UPARROW, KEY_UPARROW},
        {Down, KEY_DOWNARROW, KEY_DOWNARROW, KEY_DOWNARROW},
        {Left, KEY_LEFTARROW, KEY_LEFTARROW, KEY_LEFTARROW},
        {Right, KEY_RIGHTARROW, KEY_RIGHTARROW, KEY_RIGHTARROW},
        {A, KEY_RCTRL, KEY_ENTER, 'y'}, {B, ' ', KEY_BACKSPACE, 'n'},
        {X, ']', 0, 0}, {Y, KEY_RALT, 0, 0},
        {Minus, KEY_PAUSE, 0, 0}, {Plus, KEY_ESCAPE, KEY_ESCAPE, KEY_ESCAPE}
    };
    uint16_t previous = 0;
    int pressed_keys[sizeof(bindings) / sizeof(bindings[0])] = {};

public:
    template<typename Emit>
    void update(uint16_t buttons, PadMode mode, Emit emit)
    {
        uint16_t changed = previous ^ buttons;
        previous = buttons;
        for (unsigned i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i) {
            const Binding &binding = bindings[i];
            if (!(changed & binding.button)) continue;
            if (buttons & binding.button) {
                int key = binding.game;
                if (mode == PadMode::Menu) key = binding.menu;
                if (mode == PadMode::Prompt) key = binding.prompt;
                pressed_keys[i] = key;
                if (key) emit(key, true);
            } else {
                if (pressed_keys[i]) emit(pressed_keys[i], false);
                pressed_keys[i] = 0;
            }
        }
    }
};
}
