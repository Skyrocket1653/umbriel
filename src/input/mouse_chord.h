#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <linux/input-event-codes.h>

namespace umbriel {

  using MouseChordMask = uint32_t;
  inline constexpr std::array<uint32_t, 5> kMouseChordButtons{BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA};
  // Empty for an unordered chord; otherwise one nonempty mask per stage,
  // followed by zeros. Five physical buttons bound the number of stages.
  using MouseChordStages = std::array<MouseChordMask, kMouseChordButtons.size()>;

  constexpr size_t mouseChordStageCount(const MouseChordStages& stages) {
    size_t count = 0;
    for (const auto stage : stages) {
      if (stage == 0) {
        break;
      }
      ++count;
    }
    return count;
  }

  constexpr MouseChordMask mouseChordBit(uint32_t button) {
    if (button == BTN_BACK) {
      button = BTN_SIDE;
    } else if (button == BTN_FORWARD) {
      button = BTN_EXTRA;
    }
    for (size_t i = 0; i < kMouseChordButtons.size(); ++i) {
      if (button == kMouseChordButtons[i]) {
        return MouseChordMask{1} << i;
      }
    }
    return 0;
  }

  // Wayland event timestamps wrap at 2^32 milliseconds.
  constexpr bool mouseChordDeadlineReached(uint32_t now, uint32_t deadline) {
    return static_cast<int32_t>(now - deadline) >= 0;
  }

  // Check both the compositor clock and event timestamps. A delayed batch
  // of events must not make physically late presses appear simultaneous.
  struct MouseChordWindow {
    MouseChordMask starter = 0;
    uint32_t started = 0;
    uint32_t startedEvent = 0;
    uint32_t deadline = 0;

    uint32_t elapsed(uint32_t now, uint32_t eventTime) const {
      const auto wall = now - started;
      const auto input = eventTime - startedEvent;
      return wall > input ? wall : input;
    }

    bool expired(uint32_t now) const { return mouseChordDeadlineReached(now, deadline); }
    void setDuration(int duration) { deadline = started + static_cast<uint32_t>(duration); }
  };

  // One physical pointer's chord state. Only presses not yet dispatched can be
  // consumed; forwarded presses must retain their normal release path.
  struct MouseChordState {
    enum class Release { Forward, Replay, Consume };
    MouseChordMask held = 0;
    MouseChordMask pending = 0;
    MouseChordMask consumed = 0;
    MouseChordMask latched = 0;
    // Physical press order of currently held buttons. Releasing a button
    // removes it; re-pressing it creates a fresh position in the sequence.
    // This avoids clocks and remains correct across arbitrarily long holds.
    std::array<MouseChordMask, kMouseChordButtons.size()> pressOrder{};

    bool press(MouseChordMask bit) {
      if (bit == 0 || (held & bit) != 0) {
        return false;
      }
      for (auto& entry : pressOrder) {
        if (entry == 0) {
          entry = bit;
          held |= bit;
          return true;
        }
      }
      return false;
    }

    bool matches(MouseChordMask chord, MouseChordMask latest, const MouseChordStages& stages = {}) const {
      if (latched != 0 || (chord & latest) == 0 || (held & chord) != chord) {
        return false;
      }
      if (stages[0] == 0) {
        return true;
      }
      // Filter the live press order to this chord. Every member of a stage
      // must have been pressed before any member of the next stage.
      size_t stage = 0;
      auto remaining = stages[0];
      MouseChordMask seen = 0;
      for (const auto bit : pressOrder) {
        if ((bit & chord) == 0) {
          continue;
        }
        if ((remaining & bit) == 0) {
          return false;
        }
        seen |= bit;
        remaining &= ~bit;
        if (remaining == 0) {
          ++stage;
          remaining = stage < stages.size() ? stages[stage] : 0;
        }
      }
      return seen == chord && remaining == 0;
    }

    // A strict chord may only use presses still owned by this transaction.
    // The starter must be an annotated trigger in the first stage; subsequent
    // stages are checked against the live press order even for a partial chord.
    bool windowPrefix(MouseChordMask chord, const MouseChordStages& stages, MouseChordMask triggers,
                      MouseChordMask starter, MouseChordMask latest, uint32_t elapsed, int duration) const {
      if (duration <= 0 || elapsed >= static_cast<uint32_t>(duration) || latched != 0
          || (starter & triggers & (stages[0] != 0 ? stages[0] : chord)) == 0) {
        return false;
      }
      const auto intercepted = pending | latest;
      if ((starter & intercepted) == 0 || (intercepted & ~chord) != 0 || (held & chord) != intercepted) {
        return false; // no already-forwarded member or unrelated pending input
      }
      if (stages[0] == 0) {
        return true;
      }
      size_t stage = 0;
      auto remaining = stages[0];
      for (const auto bit : pressOrder) {
        if ((bit & intercepted) == 0) {
          continue;
        }
        if ((remaining & bit) == 0) {
          return false;
        }
        remaining &= ~bit;
        if (remaining == 0) {
          ++stage;
          remaining = stage < stages.size() ? stages[stage] : 0;
        }
      }
      return true;
    }

    void defer(MouseChordMask bit) { pending |= bit; }
    void forward(MouseChordMask bit) { pending &= ~bit; }
    void discard(MouseChordMask bit) {
      consumed |= pending & bit;
      pending &= ~bit;
    }

    void complete(MouseChordMask chord, MouseChordMask latest) {
      consumed |= (pending & chord) | latest;
      pending &= ~chord;
      latched = chord;
    }

    Release release(MouseChordMask bit) {
      held &= ~bit;
      size_t next = 0;
      for (const auto entry : pressOrder) {
        if (entry != 0 && entry != bit) {
          pressOrder[next++] = entry;
        }
      }
      while (next < pressOrder.size()) {
        pressOrder[next++] = 0;
      }
      if ((held & latched) == 0) {
        latched = 0;
      }
      if ((consumed & bit) != 0) {
        consumed &= ~bit;
        return Release::Consume;
      }
      if ((pending & bit) != 0) {
        pending &= ~bit;
        return Release::Replay;
      }
      return Release::Forward;
    }

    // Do not deliver a deferred press across a lock/capture transition.
    // Remember its release even though held state can no longer form chords.
    void cancel() {
      consumed |= pending;
      pending = 0;
      held = 0;
      latched = 0;
      pressOrder.fill(0);
    }

    bool idle() const { return (held | pending | consumed | latched) == 0; }
  };

} // namespace umbriel
