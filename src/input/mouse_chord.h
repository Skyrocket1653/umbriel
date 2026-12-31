#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <linux/input-event-codes.h>

namespace umbriel {

  using MouseChordMask = uint32_t;
  inline constexpr std::array<uint32_t, 5> kMouseChordButtons{BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA};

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

  // One physical pointer's chord state. Only presses not yet dispatched can be
  // consumed; forwarded presses must retain their normal release path.
  struct MouseChordState {
    enum class Release { Forward, Replay, Consume };
    MouseChordMask held = 0;
    MouseChordMask pending = 0;
    MouseChordMask consumed = 0;
    MouseChordMask latched = 0;

    bool press(MouseChordMask bit) {
      if ((held & bit) != 0) {
        return false;
      }
      held |= bit;
      return true;
    }

    bool matches(MouseChordMask chord, MouseChordMask latest) const {
      return latched == 0 && (chord & latest) != 0 && (held & chord) == chord;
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
    }

    bool idle() const { return (held | pending | consumed | latched) == 0; }
  };

  // Wayland event timestamps wrap at 2^32 milliseconds.
  constexpr bool mouseChordDeadlineReached(uint32_t now, uint32_t deadline) {
    return static_cast<int32_t>(now - deadline) >= 0;
  }

} // namespace umbriel
