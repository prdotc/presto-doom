#include "pad_keys.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main()
{
    using namespace presto;
    using Event = std::pair<int, bool>;
    std::vector<Event> events;
    PadKeys keys;
    auto record = [&](int key, bool down) { events.emplace_back(key, down); };
    keys.update(0, PadMode::Game, record);
    assert(events.empty());
    keys.update(Up | A, PadMode::Game, record);
    keys.update(Up | A, PadMode::Game, record);
    keys.update(Up, PadMode::Menu, record);
    keys.update(0, PadMode::Menu, record);
    assert((events == std::vector<Event>{{KEY_UPARROW,true},{KEY_RCTRL,true},
                                         {KEY_RCTRL,false},{KEY_UPARROW,false}}));
    for (auto mode : {PadMode::Game, PadMode::Menu, PadMode::Prompt}) {
        events.clear();
        keys.update(A | B | X | Y | Plus | Minus | Up | Down | Left | Right, mode, record);
        auto presses = events;
        keys.update(0, PadMode::Game, record);
        assert(events.size() == presses.size() * 2);
        for (unsigned i = 0; i < presses.size(); ++i)
            assert(events[presses.size() + i] == Event(presses[i].first, false));
        if (mode == PadMode::Game) {
            assert(presses.size() == 10);
            assert(presses[6] == Event(']', true));
            assert(presses[8] == Event(KEY_PAUSE, true));
        } else {
            assert(presses.size() == 7);
            assert(presses[4] == Event(mode == PadMode::Menu ? KEY_ENTER : 'y', true));
        }
    }
}
