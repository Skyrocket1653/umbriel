#include "input/mouse_chord.h"
#include "check.h"

#include <algorithm>
#include <array>

using namespace umbriel;

namespace {
  constexpr auto left = mouseChordBit(BTN_LEFT);
  constexpr auto right = mouseChordBit(BTN_RIGHT);
  constexpr auto middle = mouseChordBit(BTN_MIDDLE);
  constexpr auto chord = left | right | middle;
}

UMBRIEL_TEST(chordCompletesInEveryPressOrder) {
  std::array<MouseChordMask, 3> order{left, right, middle};
  int permutations = 0;
  do {
    MouseChordState state;
    for (size_t i = 0; i < order.size(); ++i) {
      CHECK(state.press(order[i]));
      CHECK_EQ(state.matches(chord, order[i]), i == 2);
      if (i < 2 && order[i] == middle) {
        state.defer(middle);
      }
    }
    state.complete(chord, order.back());
    CHECK_EQ(state.pending, MouseChordMask{0});
    CHECK_EQ(state.release(middle), MouseChordState::Release::Consume);
    for (const auto bit : {left, right}) {
      CHECK_EQ(state.release(bit), bit == order.back() ? MouseChordState::Release::Consume
                                                       : MouseChordState::Release::Forward);
    }
    CHECK(state.idle());
    ++permutations;
  } while (std::next_permutation(order.begin(), order.end()));
  CHECK_EQ(permutations, 6);
}

UMBRIEL_TEST(fourButtonChordSupportsAllPressOrdersAndTwoBuffers) {
  constexpr auto back = mouseChordBit(BTN_SIDE);
  constexpr auto forward = mouseChordBit(BTN_EXTRA);
  constexpr auto four = left | right | back | forward;
  constexpr auto buffered = back | forward;
  std::array<MouseChordMask, 4> order{left, right, back, forward};
  int permutations = 0;
  do {
    MouseChordState state;
    for (size_t i = 0; i < order.size(); ++i) {
      const auto bit = order[i];
      state.press(bit);
      CHECK_EQ(state.matches(four, bit), i == 3);
      if (i < 3 && (bit & buffered) != 0) {
        state.defer(bit);
      }
    }
    state.complete(four, order.back());
    CHECK_EQ(state.pending, MouseChordMask{0});
    for (const auto bit : order) {
      const bool consumed = (bit & buffered) != 0 || bit == order.back();
      CHECK_EQ(state.release(bit), consumed ? MouseChordState::Release::Consume : MouseChordState::Release::Forward);
    }
    CHECK(state.idle());
    ++permutations;
  } while (std::next_permutation(order.begin(), order.end()));
  CHECK_EQ(permutations, 24);
}

UMBRIEL_TEST(zeroWindowHeldChordCanUseForwardedPresses) {
  MouseChordState state;
  state.press(middle);
  state.defer(middle);
  state.forward(middle);
  state.press(left);
  state.press(right);
  CHECK(state.matches(chord, right));
  state.complete(chord, right);
  CHECK_EQ(state.release(middle), MouseChordState::Release::Forward);
  CHECK_EQ(state.release(left), MouseChordState::Release::Forward);
  CHECK_EQ(state.release(right), MouseChordState::Release::Consume);
}

UMBRIEL_TEST(quickUnboundTapReplaysPressBeforeRelease) {
  MouseChordState state;
  state.press(middle);
  state.defer(middle);
  CHECK_EQ(state.release(middle), MouseChordState::Release::Replay);
  CHECK(state.idle());
}

UMBRIEL_TEST(chordLatchesUntilAllItsButtonsAreReleased) {
  MouseChordState state;
  state.press(left);
  state.press(right);
  state.press(middle);
  state.complete(chord, middle);
  CHECK(!state.press(middle));
  CHECK_EQ(state.release(middle), MouseChordState::Release::Consume);
  state.press(middle);
  CHECK(!state.matches(chord, middle));
  state.release(left);
  state.release(right);
  state.release(middle);
  CHECK(state.idle());
  state.press(left);
  state.press(right);
  state.press(middle);
  CHECK(state.matches(chord, middle));
}

UMBRIEL_TEST(cancelDropsPendingPressAndDoesNotMatchStaleHeldButtons) {
  MouseChordState state;
  state.press(left);
  state.press(middle);
  state.defer(middle);
  state.cancel();
  CHECK_EQ(state.pending, MouseChordMask{0});
  state.press(right);
  CHECK(!state.matches(chord, right));
  CHECK_EQ(state.release(middle), MouseChordState::Release::Consume);
  CHECK_EQ(state.release(left), MouseChordState::Release::Forward);
  CHECK_EQ(state.release(right), MouseChordState::Release::Forward);
  CHECK(state.idle());
}

UMBRIEL_TEST(devicesAndUnrelatedBufferedButtonsAreIndependent) {
  MouseChordState first, second;
  first.press(left);
  second.press(right);
  first.press(middle);
  first.defer(middle);
  CHECK(!first.matches(chord, middle));
  CHECK(!second.matches(chord, right));
  const auto extra = mouseChordBit(BTN_EXTRA);
  first.press(extra);
  first.defer(extra);
  first.press(right);
  first.complete(chord, right);
  CHECK_EQ(first.pending, extra);
  CHECK_EQ(first.release(extra), MouseChordState::Release::Replay);
  CHECK_EQ(mouseChordBit(BTN_BACK), mouseChordBit(BTN_SIDE));
  CHECK_EQ(mouseChordBit(BTN_FORWARD), mouseChordBit(BTN_EXTRA));
  CHECK_EQ(mouseChordBit(BTN_TASK), MouseChordMask{0});
}

UMBRIEL_TEST(discardedDeferredPressKeepsItsPairedReleaseConsumed) {
  MouseChordState state;
  state.press(middle);
  state.defer(middle);
  state.discard(middle);
  CHECK_EQ(state.pending, MouseChordMask{0});
  CHECK_EQ(state.release(middle), MouseChordState::Release::Consume);
  CHECK(state.idle());
}

UMBRIEL_TEST(timerDeadlineSurvivesTimestampWrap) {
  CHECK(!mouseChordDeadlineReached(100, 105));
  CHECK(mouseChordDeadlineReached(105, 105));
  CHECK(mouseChordDeadlineReached(106, 105));
  CHECK(!mouseChordDeadlineReached(0xfffffffeU, 2));
  CHECK(mouseChordDeadlineReached(2, 2));
}

UMBRIEL_TEST(orderedChordRequiresMiddleBeforeBothOtherButtons) {
  constexpr MouseChordStages stages{middle, left | right};
  std::array<MouseChordMask, 3> order{left, right, middle};
  int matches = 0;
  do {
    MouseChordState state;
    for (size_t i = 0; i < order.size(); ++i) {
      state.press(order[i]);
      const bool expected = i == 2 && order.front() == middle;
      CHECK_EQ(state.matches(chord, order[i], stages), expected);
      matches += expected;
    }
  } while (std::next_permutation(order.begin(), order.end()));
  CHECK_EQ(matches, 2);
}

UMBRIEL_TEST(threeStagesRequireExactOrder) {
  constexpr MouseChordStages stages{middle, left, right};
  std::array<MouseChordMask, 3> order{left, right, middle};
  do {
    MouseChordState state;
    for (const auto bit : order) {
      state.press(bit);
    }
    CHECK_EQ(state.matches(chord, order.back(), stages), order[0] == middle && order[1] == left);
  } while (std::next_permutation(order.begin(), order.end()));
}

UMBRIEL_TEST(orderedFourButtonChordRequiresWholeFirstStage) {
  constexpr auto back = mouseChordBit(BTN_SIDE);
  constexpr auto forward = mouseChordBit(BTN_EXTRA);
  constexpr auto four = left | right | back | forward;
  constexpr MouseChordStages stages{back | forward, left | right};
  std::array<MouseChordMask, 4> order{left, right, back, forward};
  int matches = 0;
  do {
    MouseChordState state;
    for (const auto bit : order) {
      state.press(bit);
    }
    const bool expected = ((order[0] | order[1]) == (back | forward));
    CHECK_EQ(state.matches(four, order.back(), stages), expected);
    matches += expected;
  } while (std::next_permutation(order.begin(), order.end()));
  CHECK_EQ(matches, 4);
}

UMBRIEL_TEST(earlyButtonsMustBeReleasedAndPressedAgain) {
  constexpr MouseChordStages stages{middle, left | right};
  MouseChordState state;
  state.press(left);
  state.press(right);
  state.press(middle);
  CHECK(!state.matches(chord, middle, stages));
  state.release(left);
  state.press(left);
  CHECK(!state.matches(chord, left, stages));
  state.release(right);
  state.press(right);
  CHECK(state.matches(chord, right, stages));
  state.release(middle);
  state.press(middle);
  CHECK(!state.matches(chord, middle, stages));
  state.release(left);
  state.press(left);
  state.release(right);
  state.press(right);
  CHECK(state.matches(chord, right, stages));
}

UMBRIEL_TEST(zeroWindowOrderedChordsIgnoreUnrelatedButtons) {
  constexpr MouseChordStages stages{middle, left | right};
  MouseChordState state;
  state.press(middle);
  state.defer(middle);
  state.forward(middle);
  state.press(mouseChordBit(BTN_SIDE));
  state.press(right);
  state.press(left);
  CHECK(state.matches(chord, left, stages));
  state.complete(chord, left);
  state.release(left);
  state.press(left);
  CHECK(!state.matches(chord, left, stages));
  state.cancel();
  state.press(left);
  state.press(right);
  state.press(middle);
  CHECK(!state.matches(chord, middle, stages));
}

namespace {
  constexpr auto forward = mouseChordBit(BTN_EXTRA);
  constexpr auto strictChord = middle | right | forward;
  constexpr MouseChordStages strictStages{middle, right | forward};
  bool prefix(const MouseChordState& state, MouseChordMask starter, MouseChordMask latest, uint32_t elapsed,
              int duration = 5) {
    return state.windowPrefix(strictChord, strictStages, middle, starter, latest, elapsed, duration);
  }
}

UMBRIEL_TEST(strictWindowConsumesEveryPressAndRelease) {
  for (const auto first : {right, forward}) {
    const auto last = (right | forward) ^ first;
    MouseChordState state;
    state.press(middle);
    CHECK(prefix(state, middle, middle, 0));
    state.defer(middle);
    state.press(first);
    CHECK(prefix(state, middle, first, 2));
    state.defer(first);
    state.press(last);
    CHECK(prefix(state, middle, last, 4));
    CHECK(state.matches(strictChord, last, strictStages));
    state.complete(strictChord, last);
    CHECK_EQ(state.pending, MouseChordMask{0});
    for (const auto bit : {middle, first, last}) {
      CHECK_EQ(state.release(bit), MouseChordState::Release::Consume);
    }
    CHECK(state.idle());
  }
}

UMBRIEL_TEST(strictWindowRejectsEveryPressAtOrAfterDeadline) {
  for (const uint32_t elapsed : {5u, 6u, 50u}) {
    MouseChordState state;
    state.press(middle);
    state.defer(middle);
    state.press(right);
    CHECK(prefix(state, middle, right, 2));
    state.defer(right);
    state.press(forward);
    CHECK(!prefix(state, middle, forward, elapsed));
    CHECK(prefix(state, middle, forward, elapsed, 100));
    // The original shorter window cannot be extended by a subsequent press.
    state.forward(middle);
    state.forward(right);
    CHECK(!prefix(state, middle, forward, 1));
    for (const auto bit : {middle, right, forward}) {
      CHECK_EQ(state.release(bit), MouseChordState::Release::Forward);
    }
    CHECK(state.idle());
  }
}

UMBRIEL_TEST(strictWindowNeverStartsOnOrdinaryButtonsOrUsesPreheldButtons) {
  for (const auto early : {right, forward}) {
    MouseChordState state;
    state.press(early);
    CHECK(!prefix(state, early, early, 0));
    state.press(middle);
    CHECK(!prefix(state, middle, middle, 0));
    state.release(early);
    state.press(early);
    CHECK(!prefix(state, middle, early, 2));
    state.release(middle);
    state.release(early);
    state.press(middle);
    CHECK(prefix(state, middle, middle, 0));
  }
}

UMBRIEL_TEST(strictWindowRejectsUnrelatedAndOutOfStageButtons) {
  const auto back = mouseChordBit(BTN_SIDE);
  MouseChordState state;
  state.press(middle);
  state.defer(middle);
  state.press(back);
  CHECK(!prefix(state, middle, back, 1));
  state.release(back);
  state.press(forward);
  const MouseChordStages sequential{middle, right, forward};
  CHECK(!state.windowPrefix(strictChord, sequential, middle, middle, forward, 2, 5));
  CHECK(prefix(state, middle, forward, 2));
}

UMBRIEL_TEST(strictWindowRequiresFullEarlierStageAndAcceptsEitherTrigger) {
  const auto back = mouseChordBit(BTN_SIDE);
  const auto four = back | forward | left | right;
  const MouseChordStages stages{back | forward, left | right};
  for (const auto starter : {back, forward}) {
    MouseChordState state;
    state.press(starter);
    CHECK(state.windowPrefix(four, stages, back | forward, starter, starter, 0, 5));
    state.defer(starter);
    state.press(right);
    CHECK(!state.windowPrefix(four, stages, back | forward, starter, right, 1, 5));
    state.release(right);
    const auto second = (back | forward) ^ starter;
    state.press(second);
    CHECK(state.windowPrefix(four, stages, back | forward, starter, second, 2, 5));
    state.defer(second);
    state.press(right);
    CHECK(state.windowPrefix(four, stages, back | forward, starter, right, 3, 5));
  }
}

UMBRIEL_TEST(strictWindowReleaseFailureReplaysInOriginalPressOrder) {
  MouseChordState state;
  state.press(middle);
  state.defer(middle);
  state.press(forward);
  state.defer(forward);
  // A release forces all pending presses through the normal dispatch path.
  std::array<MouseChordMask, 2> replay{};
  size_t count = 0;
  for (const auto bit : state.pressOrder) {
    if ((state.pending & bit) != 0) {
      replay[count++] = bit;
      state.forward(bit);
    }
  }
  CHECK_EQ(replay, (std::array<MouseChordMask, 2>{middle, forward}));
  CHECK_EQ(state.release(forward), MouseChordState::Release::Forward);
  state.press(right);
  CHECK(!prefix(state, middle, right, 3));
  CHECK_EQ(state.release(right), MouseChordState::Release::Forward);
  CHECK_EQ(state.release(middle), MouseChordState::Release::Forward);
  CHECK(state.idle());
}

UMBRIEL_TEST(windowUsesOriginalStartAndBothClocksIncludingWrap) {
  MouseChordWindow window{.starter = middle, .started = 0xfffffffeU, .startedEvent = 100};
  window.setDuration(5);
  CHECK_EQ(window.deadline, uint32_t{3});
  CHECK(!window.expired(2));
  CHECK(window.expired(3));
  CHECK_EQ(window.elapsed(1, 104), uint32_t{4});
  CHECK_EQ(window.elapsed(1, 106), uint32_t{6});
  CHECK_EQ(window.elapsed(5, 101), uint32_t{7});
  window.setDuration(3);
  CHECK_EQ(window.deadline, uint32_t{1});
  CHECK(window.expired(1));
}

int main() { return RUN_TESTS(); }
