#pragma once

#include <cstdint>

namespace nxnow::input
{

enum class OverlayChordHalf
{
    None,
    Minus,
    Plus,
};

struct OverlayChordState
{
    OverlayChordHalf pending_half = OverlayChordHalf::None;
    std::int64_t pending_since_ms = 0;
    bool disqualified             = false;
};

struct OverlayChordDecision
{
    bool toggle_overlay = false;
    bool preempt_input  = false;
    OverlayChordState next_state;
};

inline OverlayChordDecision EvaluateOverlayChord(
    bool minus_pressed,
    bool plus_pressed,
    const OverlayChordState& state,
    std::int64_t now_ms,
    std::int64_t grace_ms = 120)
{
    if (minus_pressed && plus_pressed)
    {
        if (state.disqualified)
            return {false, false, state};
        return {true, true, {}};
    }

    const OverlayChordHalf pressed_half =
        minus_pressed == plus_pressed
            ? OverlayChordHalf::None
            : (minus_pressed ? OverlayChordHalf::Minus : OverlayChordHalf::Plus);
    if (pressed_half == OverlayChordHalf::None)
        return {};

    if (state.disqualified)
    {
        OverlayChordState next = state;
        if (state.pending_half != pressed_half)
            next = {pressed_half, now_ms, true};
        return {false, false, next};
    }

    if (state.pending_half == OverlayChordHalf::None ||
        state.pending_half != pressed_half)
    {
        return {false, true, {pressed_half, now_ms, false}};
    }

    OverlayChordState next = state;
    next.disqualified = now_ms - state.pending_since_ms >= grace_ms;
    return {false, !next.disqualified, next};
}

struct StreamShortcutDecision
{
    bool toggle_stats = false;
    bool toggle_keyboard = false;
    bool exit_stream = false;
    // The buttons belong to a shortcut this frame: the game does not get them.
    bool capture = false;
    // A shortcut was recognised: a View or Menu held back is no tap to replay.
    bool chord = false;
};

// The stream's shortcuts, the same on every controller:
// - Start + Select (Menu + View, + and −) tapped: the keyboard opens, or closes;
// - Start + Select held 5 seconds: the session ends;
// - LB + RB + Select (L + R + −): the stream statistics.
// A lone Start or Select waits 120 ms for its partner before reaching the
// game (no wait while the keyboard is open: the keyboard owns them then).
class StreamShortcutChord
{
  public:
    static constexpr std::int64_t kExitHoldMs = 5000;

    // keyboard_open: the purple keyboard is on screen. allow_keyboard: a tap
    // may open or close it now. allow_stats: the statistics may toggle now.
    StreamShortcutDecision Update(bool select, bool start, bool lb, bool rb, bool keyboard_open,
                                  bool allow_keyboard, bool allow_stats, std::int64_t now_ms)
    {
        const bool pair = select && start;
        if (!pair)
            pair_since_ms_ = -1;
        else if (pair_since_ms_ < 0)
            pair_since_ms_ = now_ms;
        // The exit always wins, the keyboard open or not.
        if (pair && now_ms - pair_since_ms_ >= kExitHoldMs)
        {
            const bool fire = armed_ != Armed::Exited;
            armed_ = Armed::Exited;
            return {false, false, fire, true, true};
        }
        switch (armed_)
        {
        case Armed::Exited:
        case Armed::Spent:
            if (!select && !start)
                Reset();
            return Captured();
        case Armed::Keyboard:
            if (!allow_keyboard)
                armed_ = Armed::Spent;
            else if (!select && !start)
            {
                Reset();
                return {false, true, false, true, true};
            }
            return Captured();
        case Armed::Stats:
            if (pair)
                armed_ = allow_keyboard ? Armed::Keyboard : Armed::Spent;
            else if (!allow_stats)
                armed_ = Armed::Spent;
            else if (!select)
            {
                Reset();
                return {true, false, false, true, true};
            }
            return Captured();
        case Armed::None:
            break;
        }

        const auto decision = EvaluateOverlayChord(select, start, half_, now_ms, keyboard_open ? kNoWait : 120);
        half_ = decision.next_state;
        if (decision.toggle_overlay)
        {
            half_ = {};
            armed_ = allow_keyboard ? Armed::Keyboard : Armed::Spent;
            return Captured();
        }
        // Select joined by both bumpers before it reached the game.
        if (select && !start && lb && rb && decision.preempt_input)
        {
            half_ = {};
            armed_ = allow_stats ? Armed::Stats : Armed::Spent;
            return Captured();
        }
        return {false, false, false, decision.preempt_input, false};
    }

  private:
    enum class Armed
    {
        None,
        Keyboard,
        Stats,
        // Recognised but not to act (a modal came up): held until let go.
        Spent,
        Exited,
    };
    static constexpr std::int64_t kNoWait = INT64_MAX / 2;

    static StreamShortcutDecision Captured() { return {false, false, false, true, true}; }
    void Reset()
    {
        armed_ = Armed::None;
        half_ = {};
    }

    OverlayChordState half_;
    Armed armed_ = Armed::None;
    std::int64_t pair_since_ms_ = -1;
};

} // namespace nxnow::input
