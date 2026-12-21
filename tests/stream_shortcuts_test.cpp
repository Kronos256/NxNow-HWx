#include "stream_overlay_policy.hpp"

#include <cassert>
#include <cstdint>
#include <initializer_list>

namespace
{
using nxnow::input::StreamShortcutChord;
using nxnow::input::StreamShortcutDecision;

constexpr int kSelect = 1, kStart = 2, kLB = 4, kRB = 8;

struct Run
{
    StreamShortcutChord chord;
    std::int64_t now = 1000;
    bool keyboard_open = false;
    bool allow_keyboard = true;
    bool allow_stats = true;
    int stats = 0, keyboards = 0, exits = 0;

    StreamShortcutDecision Step(int held, std::int64_t frame_ms = 16)
    {
        const auto d = chord.Update(held & kSelect, held & kStart, held & kLB, held & kRB, keyboard_open,
                                    allow_keyboard, allow_stats, now);
        now += frame_ms;
        stats += d.toggle_stats;
        keyboards += d.toggle_keyboard;
        exits += d.exit_stream;
        return d;
    }
};
} // namespace

int main()
{
    // Start + Select tapped, in any order and let go in any order: the
    // keyboard toggles once, on release; the game gets neither button.
    for (int first : {kSelect, kStart, kSelect | kStart})
    {
        for (int release_first : {kSelect, kStart})
        {
            Run r;
            for (int repeat = 0; repeat < 3; ++repeat)
            {
                auto d = r.Step(first);
                assert(d.capture && !d.toggle_keyboard);
                d = r.Step(kSelect | kStart);
                assert(d.capture && d.chord && !d.toggle_keyboard);
                for (int frame = 0; frame < 60; ++frame)
                {
                    d = r.Step(kSelect | kStart);
                    assert(d.capture && !d.toggle_keyboard && !d.exit_stream && !d.toggle_stats);
                }
                d = r.Step((kSelect | kStart) & ~release_first);
                assert(d.capture && !d.toggle_keyboard);
                d = r.Step(0);
                assert(d.toggle_keyboard && d.capture);
                d = r.Step(0);
                assert(!d.capture && !d.toggle_keyboard);
            }
            assert(r.keyboards == 3 && r.stats == 0 && r.exits == 0);
        }
    }

    // Held 5 seconds: the session ends once, the keyboard open or not, and
    // letting go afterwards toggles nothing.
    for (bool open : {false, true})
    {
        Run r;
        r.keyboard_open = open;
        while (r.now < 1000 + StreamShortcutChord::kExitHoldMs)
            assert(!r.Step(kSelect | kStart, 100).exit_stream);
        assert(r.Step(kSelect | kStart).exit_stream);
        for (int frame = 0; frame < 30; ++frame)
            assert(r.Step(kSelect | kStart).capture);
        assert(r.Step(kStart).capture);
        assert(r.Step(0).capture);
        assert(!r.Step(0).capture);
        assert(r.exits == 1 && r.keyboards == 0 && r.stats == 0);
    }

    // Let go at 4.9 seconds: the keyboard, no exit.
    {
        Run r;
        for (int frame = 0; frame < 49; ++frame)
            r.Step(kSelect | kStart, 100);
        assert(r.Step(0).toggle_keyboard);
        assert(r.exits == 0 && r.keyboards == 1);
    }

    // A lone half reaches the game after 120 ms; its partner coming later is
    // no keyboard, though held 5 seconds it still ends the session.
    {
        Run r;
        assert(r.Step(kStart, 60).capture);
        assert(r.Step(kStart, 60).capture);
        assert(!r.Step(kStart, 60).capture);
        assert(!r.Step(kStart | kSelect, 60).capture);
        r.Step(0);
        assert(r.keyboards == 0);
        Run held;
        held.Step(kStart, 200);
        for (int frame = 0; frame < 60; ++frame)
            held.Step(kStart | kSelect, 100);
        assert(held.exits == 1 && held.keyboards == 0);
    }

    // The keyboard open owns both buttons: no 120 ms limit to close it.
    {
        Run r;
        r.keyboard_open = true;
        for (int frame = 0; frame < 20; ++frame)
            assert(r.Step(kSelect, 50).capture);
        assert(r.Step(kSelect | kStart).chord);
        r.Step(0);
        assert(r.keyboards == 1);
    }

    // LB + RB held, Select pressed: the statistics, when Select is let go.
    // The bumpers alone stay the game's.
    {
        Run r;
        for (int frame = 0; frame < 20; ++frame)
            assert(!r.Step(kLB | kRB).capture);
        auto d = r.Step(kLB | kRB | kSelect);
        assert(d.capture && d.chord && !d.toggle_stats);
        for (int frame = 0; frame < 20; ++frame)
            assert(r.Step(kLB | kRB | kSelect).capture);
        d = r.Step(kLB | kRB);
        assert(d.toggle_stats && d.capture);
        assert(!r.Step(kLB | kRB).capture);
        assert(!r.Step(0).capture);
        assert(r.stats == 1 && r.keyboards == 0 && r.exits == 0);
        // Select first, the bumpers within its 120 ms: the statistics too.
        r.Step(kSelect, 40);
        r.Step(kSelect | kLB, 40);
        assert(r.Step(kSelect | kLB | kRB).chord);
        r.Step(kLB | kRB);
        assert(r.stats == 2);
        r.Step(0);
        // Select already the game's: the bumpers after it are no shortcut.
        r.Step(kSelect, 200);
        assert(!r.Step(kSelect | kLB | kRB).capture);
        r.Step(0);
        assert(r.stats == 2);
    }

    // Select alone: the game gets it after 120 ms, and no statistics.
    {
        Run r;
        assert(r.Step(kSelect, 130).capture);
        assert(!r.Step(kSelect, 100).capture);
        r.Step(0);
        assert(r.stats == 0 && r.keyboards == 0);
    }

    // The statistics, with the keyboard open: nothing, held until let go.
    {
        Run r;
        r.keyboard_open = true;
        r.allow_stats = false;
        assert(r.Step(kLB | kRB | kSelect).capture);
        assert(r.Step(kLB | kRB).capture);
        r.Step(0);
        assert(r.stats == 0);
    }

    // Start joining LB + RB + Select: the keyboard, not the statistics.
    {
        Run r;
        r.Step(kLB | kRB | kSelect);
        r.Step(kLB | kRB | kSelect | kStart);
        r.Step(kLB | kRB);
        r.Step(0);
        assert(r.keyboards == 1 && r.stats == 0);
    }

    // A modal appearing mid-chord cancels the keyboard, including on release.
    {
        Run r;
        assert(r.Step(kSelect | kStart).capture);
        r.allow_keyboard = false;
        assert(r.Step(kSelect | kStart).capture);
        r.allow_keyboard = true;
        assert(r.Step(0).capture);
        assert(!r.Step(0).capture);
        assert(r.keyboards == 0);
        // Held while the keyboard may not open: nothing either.
        r.allow_keyboard = false;
        r.Step(kSelect | kStart);
        r.allow_keyboard = true;
        r.Step(0);
        assert(r.keyboards == 0);
    }
}
