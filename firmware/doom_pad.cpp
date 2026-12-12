#include "pad_keys.hpp"
#include "pico/time.h"

extern "C" void presto_post_key(int key, int down);

namespace {
presto::Pad pad;
presto::PadKeys keys;
bool connected;
absolute_time_t next_poll;
}

extern "C" void presto_pad_init()
{
    pad.init_bus();
}

extern "C" void presto_pad_poll(int menu, int prompt)
{
    if (!time_reached(next_poll)) return;
    if (!connected) connected = pad.connect();
    uint16_t buttons = 0;
    if (connected) connected = pad.poll(buttons);
    auto mode = prompt ? presto::PadMode::Prompt :
                menu ? presto::PadMode::Menu : presto::PadMode::Game;
    keys.update(buttons, mode, presto_post_key);
    next_poll = make_timeout_time_ms(connected ? 4 : 500);
}
