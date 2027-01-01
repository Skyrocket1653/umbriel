#include "check.h"
#include "input/gesture_physics.h"
#include "overview/caption_layout.h"
#include "overview/navigation.h"
#include "overview/navigation_controls.h"

#include <cmath>
#include <cstdint>

using umbriel::GesturePhysics;
using umbriel::NavigationSource;
using umbriel::OverviewNavigation;

namespace {

  // The row a filmstrip release from row 0 lands on, the way the overview settles it at zoom 0.5: `travel` scroll units
  // in 10 ms events at `unitsPerSec`, a release sample 10 ms after the last one, then the projection rounded onto one
  // of six rows.
  int landingRow(double travel, double unitsPerSec) {
    OverviewNavigation nav;
    const int events = static_cast<int>(std::ceil(travel * 100.0 / unitsPerSec));
    uint32_t timeMsec = 10;
    for (int i = 0; i < events; ++i, timeMsec += 10) {
      nav.update(0, travel / events, timeMsec);
    }
    nav.update(0, 0, timeMsec);
    const double scale = OverviewNavigation::travelScale(1.0, 0.5, 1.0, OverviewNavigation::kScrollTravel.workspace);
    return GesturePhysics::stepTarget(nav.projectedPosition() * scale, 0, 5);
  }

} // namespace

UMBRIEL_TEST(diagonalInputLocksOnceAndRetainsInitialTravel) {
  OverviewNavigation nav;
  nav.update(7, 5, 10);
  CHECK_EQ(nav.axis(), OverviewNavigation::Axis::Pending);
  nav.update(7, 5, 20);
  CHECK_EQ(nav.axis(), OverviewNavigation::Axis::Horizontal);
  CHECK_EQ(nav.position(), 14.0);
  nav.update(-4, 100, 30);
  CHECK_EQ(nav.axis(), OverviewNavigation::Axis::Horizontal);
  CHECK_EQ(nav.position(), 10.0);
  nav.reset();
  nav.update(0, -20, 40);
  CHECK_EQ(nav.axis(), OverviewNavigation::Axis::Vertical);
  CHECK_EQ(nav.position(), -20.0);
}

UMBRIEL_TEST(releaseAfterPauseDoesNotRetainFlickVelocity) {
  OverviewNavigation nav;
  nav.update(0, 20, 100);
  nav.update(0, 20, 120);
  CHECK(nav.projectedPosition() > nav.position());
  nav.update(0, 0, 400);
  CHECK_EQ(nav.projectedPosition(), 40.0);
}

UMBRIEL_TEST(filmstripReleaseLandsByDistanceAndSpeedTogether) {
  // 0.625 of a row released gently settles on the next row, not the one after.
  CHECK_EQ(landingRow(250, 1000), 1);
  // The same distance flicked hard carries across several rows. The projection curve needs a release that is fast on
  // the accelerated scale gestures report, now that the projection is an S-curve over it rather than a linear one.
  CHECK(landingRow(250, 8000) > 2);
  // No release speed carries the filmstrip past its last row.
  CHECK_EQ(landingRow(1000, 20000), 5);
}

UMBRIEL_TEST(travelCoversOneStepWhateverTheScreenMeasures) {
  for (const auto source : {NavigationSource::Scroll, NavigationSource::Swipe}) {
    const auto travel = OverviewNavigation::travelFor(source);
    // One step of travel is one workspace, and at zoom 1 one viewport of strip on any screen.
    CHECK_EQ(OverviewNavigation::travelScale(1.0, 1.0, 1.0, travel.workspace) * travel.workspace, 1.0);
    for (const double extent : {720.0, 1280.0, 2160.0, 3840.0}) {
      const double scale = OverviewNavigation::travelScale(extent, 1.0, 1.0, travel.viewport);
      CHECK_NEAR(scale * travel.viewport, extent, 0.000001);
      // Half the factor, twice the travel for the same distance.
      CHECK_NEAR(OverviewNavigation::travelScale(extent, 1.0, 0.5, travel.viewport) * 2.0, scale, 0.000001);
    }
  }
  // Accelerated swipe deltas and unaccelerated scroll units are not the same distance.
  CHECK(
      OverviewNavigation::travelFor(NavigationSource::Swipe).workspace
      != OverviewNavigation::travelFor(NavigationSource::Scroll).workspace
  );
}

UMBRIEL_TEST(navigationControlsRespectAnchorsAndUsableArea) {
  using namespace umbriel;
  const NavigationBox area{-1280, 32, 1280, 688};
  for (const auto anchor : {NavigationAnchor::TopLeft, NavigationAnchor::Top, NavigationAnchor::TopRight,
                            NavigationAnchor::Left, NavigationAnchor::Center, NavigationAnchor::Right,
                            NavigationAnchor::BottomLeft, NavigationAnchor::Bottom, NavigationAnchor::BottomRight}) {
    const auto boxes = navigationControlBoxes(area, anchor, 32, 4, 16, 0, 0, NavigationLayout::Dpad);
    CHECK(boxes.has_value());
    for (const auto& box : *boxes) {
      CHECK(area.contains(box.x, box.y));
      CHECK(area.contains(box.x + box.width - 1, box.y + box.height - 1));
      CHECK(!box.contains(box.x + box.width, box.y));
    }
    CHECK_EQ((*boxes)[0].x, (*boxes)[2].x);
    CHECK_EQ((*boxes)[1].y, (*boxes)[3].y);
  }
  const auto bottomRight = navigationControlBoxes(area, NavigationAnchor::BottomRight, 32, 4, 16, 0, 0, NavigationLayout::Dpad);
  CHECK_EQ((*bottomRight)[3].x + 32, -16);
  CHECK_EQ((*bottomRight)[3].y + 32, 704);
  const auto custom = navigationControlBoxes(area, NavigationAnchor::Custom, 32, 4, 16, 90000, -100, NavigationLayout::Dpad);
  CHECK_EQ((*custom)[3].x + 32, 0);
  CHECK_EQ((*custom)[0].y, 32);
  CHECK(!navigationControlBoxes({0, 0, 80, 60}, NavigationAnchor::Center, 32, 4, 0, 0, 0, NavigationLayout::Dpad));
}

UMBRIEL_TEST(gridControlLayoutKeepsDirectionIndicesAndDistinctHitBoxes) {
  using namespace umbriel;
  const auto boxes = navigationControlBoxes(
      {0, 0, 2560, 1440}, NavigationAnchor::BottomRight, 64, 10, 16, 0, 0
  );
  CHECK(boxes.has_value());
  if (!boxes) {
    return;
  }
  const auto& up = (*boxes)[static_cast<size_t>(NavigationDirection::Up)];
  const auto& left = (*boxes)[static_cast<size_t>(NavigationDirection::Left)];
  const auto& down = (*boxes)[static_cast<size_t>(NavigationDirection::Down)];
  const auto& right = (*boxes)[static_cast<size_t>(NavigationDirection::Right)];
  CHECK_EQ(up.x, 2406);
  CHECK_EQ(up.y, 1286);
  CHECK_EQ(down.x, up.x);
  CHECK_EQ(down.y, up.y + 74);
  CHECK_EQ(right.x, up.x + 74);
  CHECK_EQ(right.y, up.y);
  CHECK_EQ(left.x, right.x);
  CHECK_EQ(left.y, down.y);
  CHECK_EQ(left.x + left.width, 2544);
  CHECK_EQ(left.y + left.height, 1424);
  for (size_t i = 0; i < boxes->size(); ++i) {
    const auto& box = (*boxes)[i];
    for (size_t j = 0; j < boxes->size(); ++j) {
      CHECK_EQ((*boxes)[j].contains(box.x + 32, box.y + 32), i == j);
    }
    // The spacing between buttons is not a clickable surface.
    CHECK(!box.contains(up.x + 64, up.y + 64));
  }
}

UMBRIEL_TEST(gridControlsFitSmallerOutputsAndRespectAnchors) {
  using namespace umbriel;
  const NavigationBox area{-100, 25, 80, 80};
  for (const auto anchor : {NavigationAnchor::TopLeft, NavigationAnchor::Top, NavigationAnchor::TopRight,
                            NavigationAnchor::Left, NavigationAnchor::Center, NavigationAnchor::Right,
                            NavigationAnchor::BottomLeft, NavigationAnchor::Bottom, NavigationAnchor::BottomRight,
                            NavigationAnchor::Custom}) {
    const auto boxes = navigationControlBoxes(area, anchor, 32, 4, 16, 90000, -100, NavigationLayout::Grid);
    CHECK(boxes.has_value());
    if (boxes) {
      for (const auto& box : *boxes) {
        CHECK(area.contains(box.x, box.y));
        CHECK(area.contains(box.x + box.width - 1, box.y + box.height - 1));
      }
    }
  }
  CHECK(!navigationControlBoxes(area, NavigationAnchor::Center, 32, 4, 0, 0, 0, NavigationLayout::Dpad));
  CHECK(!navigationControlBoxes({0, 0, 67, 68}, NavigationAnchor::Center, 32, 4, 0, 0, 0, NavigationLayout::Grid));
}

UMBRIEL_TEST(allGridPermutationsKeepTheDirectionAtItsRequestedCell) {
  using namespace umbriel;
  auto order = NavigationGridOrder{
      NavigationDirection::Up, NavigationDirection::Left, NavigationDirection::Down, NavigationDirection::Right,
  };
  int permutations = 0;
  do {
    const auto boxes = navigationControlBoxes(
        {0, 0, 100, 100}, NavigationAnchor::TopLeft, 32, 4, 0, 0, 0, NavigationLayout::Grid, order
    );
    CHECK(boxes.has_value());
    if (boxes) {
      for (size_t cell = 0; cell < order.size(); ++cell) {
        const auto& box = (*boxes)[static_cast<size_t>(order[cell])];
        CHECK_EQ(box.x, static_cast<int>(cell % 2) * 36);
        CHECK_EQ(box.y, static_cast<int>(cell / 2) * 36);
        for (size_t direction = 0; direction < boxes->size(); ++direction) {
          CHECK_EQ((*boxes)[direction].contains(box.x + 16, box.y + 16), direction == static_cast<size_t>(order[cell]));
        }
      }
    }
    ++permutations;
  } while (std::next_permutation(order.begin(), order.end()));
  CHECK_EQ(permutations, 24);
}

UMBRIEL_TEST(gridOrderRejectsUnknownOrRepeatedDirectionsAndDoesNotAffectDpad) {
  using namespace umbriel;
  CHECK_EQ(parseNavigationGridOrder({"up", "right", "down", "left"}), std::optional{kDefaultNavigationGridOrder});
  CHECK(!parseNavigationGridOrder({"up", "right", "up", "left"}));
  CHECK(!parseNavigationGridOrder({"up", "right", "down", "north"}));
  const auto custom = parseNavigationGridOrder({"left", "right", "up", "down"});
  CHECK(custom.has_value());
  if (!custom) {
    return;
  }
  const auto dpad = navigationControlBoxes(
      {0, 0, 200, 200}, NavigationAnchor::TopLeft, 32, 4, 0, 0, 0, NavigationLayout::Dpad, *custom
  );
  CHECK(dpad.has_value());
  if (dpad) {
    CHECK_EQ((*dpad)[static_cast<size_t>(NavigationDirection::Up)].x, 36);
    CHECK_EQ((*dpad)[static_cast<size_t>(NavigationDirection::Left)].y, 36);
  }
  auto invalid = *custom;
  invalid[0] = invalid[1];
  CHECK(!validNavigationGridOrder(invalid));
  const auto fallback = navigationControlBoxes(
      {0, 0, 100, 100}, NavigationAnchor::TopLeft, 32, 4, 0, 0, 0, NavigationLayout::Grid, invalid
  );
  CHECK(fallback.has_value());
  if (fallback) {
    CHECK_EQ((*fallback)[static_cast<size_t>(NavigationDirection::Up)].x, 0);
    CHECK_EQ((*fallback)[static_cast<size_t>(NavigationDirection::Left)].x, 36);
    CHECK_EQ((*fallback)[static_cast<size_t>(NavigationDirection::Left)].y, 36);
  }
}

UMBRIEL_TEST(fullscreenBandPaddingRetainsAtLeastHalfTheGap) {
  using umbriel::overviewBandPadding;
  CHECK_NEAR(overviewBandPadding(57.6, 0.4, 0.4, 10, 4), 5.6, 0.00001);
  CHECK_EQ(overviewBandPadding(12.0, 0.4, 0.4, 100, 4), 3.0);
  CHECK_EQ(overviewBandPadding(144.0, 1.0, 0.4, 10, 4), 0.0);
  CHECK_EQ(overviewBandPadding(0.0, 0.4, 0.4, 10, 4), 0.0);
}

namespace {
  const umbriel::ControlGroupOrder legacyGroups{
      umbriel::ControlGroup::Navigation, umbriel::ControlGroup::MoveWindow,
      umbriel::ControlGroup::NavigateWorkspace, umbriel::ControlGroup::ReorderWorkspace,
      umbriel::ControlGroup::CreateWorkspace, umbriel::ControlGroup::CreateAndMove,
  };
}

UMBRIEL_TEST(managementGridDefaultGroupsAndGaps) {
  using namespace umbriel;
  const auto boxes = overviewControlBoxes(
      {0, 0, 2560, 1440}, NavigationAnchor::BottomRight, 64, 10, 16, 0, 0,
      true, false, kDefaultNavigationGridOrder, kDefaultNavigationGridOrder, legacyGroups, 22, 34
  );
  CHECK(boxes.has_value());
  if (!boxes) {
    return;
  }
  const auto& b = *boxes;
  CHECK_EQ(b[0].y, 1286);
  CHECK_EQ(b[0].x + 74, b[3].x);
  CHECK_EQ(b[0].y + 74, b[2].y);
  CHECK_EQ(b[3].x + 64 + 22, b[4].x);
  CHECK_EQ(b[7].x + 64 + 34, b[8].x);
  CHECK_EQ(b[8].x + 64 + 22, b[10].x);
  CHECK_EQ(b[10].x + 64 + 22, b[12].x);
  CHECK_EQ(b[12].x + 64, 2544);
  CHECK_EQ(b[14].width, 0);
  CHECK_EQ(b[15].width, 0);
  for (size_t i = 0; i < 14; ++i) {
    for (size_t j = 0; j < b.size(); ++j) {
      CHECK_EQ(b[j].contains(b[i].x + 32, b[i].y + 32), i == j);
    }
  }
}

UMBRIEL_TEST(managementGroupsAndEveryPairCanBeReordered) {
  using namespace umbriel;
  const auto groups = parseControlGroupOrder(
      {"create_and_move", "reorder_workspace", "create_workspace", "navigate_workspace", "move_window", "navigate_window"}
  );
  CHECK(groups.has_value());
  if (!groups) {
    return;
  }
  const auto boxes = overviewControlBoxes(
      {100, 200, 400, 220}, NavigationAnchor::Custom, 32, 4, 0, 15, 20, true, true,
      kDefaultNavigationGridOrder, *parseNavigationGridOrder({"left", "right", "up", "down"}),
      *groups, 8, 8, {true, true, true, true}
  );
  CHECK(boxes.has_value());
  if (boxes) {
    const auto& b = *boxes;
    CHECK_EQ(b[15].x, 115);
    CHECK_EQ(b[15].y, 220);
    CHECK_EQ(b[14].y, 256);
    CHECK_EQ(b[11].x, 155);
    CHECK_EQ(b[13].x, 195);
    CHECK_EQ(b[9].x, 235);
    CHECK_EQ(b[5].x, 275);
    CHECK_EQ(b[5].y, 220);
    CHECK_EQ(b[4].y, 256);
    CHECK_EQ(b[0].x, 351);
    CHECK_EQ(b[0].y, 220);
  }
  CHECK(!parseControlGroupOrder({"navigate_window", "navigate_window", "move_window", "navigate_workspace", "create_workspace", "create_and_move"}));
  CHECK(!parseControlGroupOrder({"navigate_window", "move_window", "navigate_workspace", "reorder_workspace", "create_workspace", "unknown"}));
}

UMBRIEL_TEST(managementGridDisabledAndSmallOutput) {
  using namespace umbriel;
  const auto boxes = overviewControlBoxes(
      {0, 0, 100, 100}, NavigationAnchor::BottomRight, 32, 4, 4, 0, 0, false, true,
      kDefaultNavigationGridOrder, kDefaultNavigationGridOrder, kDefaultControlGroupOrder
  );
  CHECK(boxes.has_value());
  if (boxes) {
    CHECK_EQ((*boxes)[3].x + 32, 96);
    for (size_t i = 4; i < boxes->size(); ++i) {
      CHECK_EQ((*boxes)[i].width, 0);
    }
  }
  CHECK(!overviewControlBoxes(
      {0, 0, 100, 100}, NavigationAnchor::BottomRight, 32, 4, 4, 0, 0, true, false,
      kDefaultNavigationGridOrder, kDefaultNavigationGridOrder, kDefaultControlGroupOrder
  ));
}

UMBRIEL_TEST(allManagementGroupPermutationsFitAndNeverOverlap) {
  using namespace umbriel;
  auto order = legacyGroups;
  int permutations = 0;
  do {
    const auto boxes = overviewControlBoxes(
        {100, 200, 640, 200}, NavigationAnchor::BottomRight, 40, 4, 10, 0, 0,
        true, true, kDefaultNavigationGridOrder, kDefaultNavigationGridOrder, order, 12, 24
    );
    CHECK(boxes.has_value());
    if (boxes) {
      for (size_t i = 0; i < 16; ++i) {
        const auto& a = (*boxes)[i];
        CHECK(a.x >= 100 && a.x + a.width <= 730);
        CHECK(a.y >= 200 && a.y + a.height <= 390);
        for (size_t j = i + 1; j < 16; ++j) {
          const auto& b = (*boxes)[j];
          CHECK(a.x + a.width <= b.x || b.x + b.width <= a.x
                || a.y + a.height <= b.y || b.y + b.height <= a.y);
        }
      }
    }
    ++permutations;
  } while (std::next_permutation(order.begin(), order.end()));
  CHECK_EQ(permutations, 720);
}

UMBRIEL_TEST(expandedGridIsOrderedFitsUserOutputAndPreservesActionIds) {
  using namespace umbriel;
  const auto boxes = overviewControlBoxes(
      {0, 0, 2560, 1440}, NavigationAnchor::BottomRight, 64, 10, 16, 0, 0, true, true,
      kDefaultNavigationGridOrder, kDefaultNavigationGridOrder, kDefaultControlGroupOrder, 12, 20
  );
  CHECK(boxes.has_value());
  if (!boxes) return;
  const auto& b = *boxes;
  CHECK_EQ(b[CycleWidth].x, b[CycleHeight].x);
  CHECK_EQ(b[Maximize].x, b[MaximizeEdges].x);
  CHECK_EQ(b[CycleWidth].y + 74, b[CycleHeight].y);
  CHECK(b[Fullscreen].x > b[Maximize].x);
  CHECK(b[ToggleFloating].x > b[Fullscreen].x);
  CHECK(b[CloseWindow].x > b[ToggleTabbed].x);
  CHECK(b[8].x > b[CloseWindow].x);
  CHECK(b[ToggleWorkspaceLayout].x > b[14].x);
  CHECK_EQ(b[DeleteWorkspace].x + 64, 2544);
  CHECK_EQ(b[NextTab].x, b[PreviousTab].x);
  CHECK_EQ(b[NextTab].y + 74, b[PreviousTab].y);
  CHECK_EQ(b[ToggleFloating].x, b[FocusFloating].x);
  CHECK_EQ(kManagementActionNames[PreviousTab - 4], std::string_view{"column-focus-tab-previous"});
  CHECK_EQ(kManagementActionNames[NextTab - 4], std::string_view{"column-focus-tab-next"});
  CHECK(parseExtraControlOrder(1, {"previous_tab", "next_tab"}).has_value());
  CHECK(!parseExtraControlOrder(0, {"previous_tab"}).has_value());
  CHECK_EQ(kManagementActionNames[KillWindow - 4], std::string_view{"window-kill"});
  CHECK_EQ(kManagementActionNames[ToggleWorkspaceLayout - 4], std::string_view{"workspace-set-layout toggle"});
  for (size_t i = 0; i < b.size(); ++i) {
    CHECK_EQ(b[i].width, 64);
    CHECK(b[i].x >= 0 && b[i].x + b[i].width <= 2560);
    CHECK(b[i].y >= 0 && b[i].y + b[i].height <= 1440);
    for (size_t j = 0; j < b.size(); ++j) {
      CHECK_EQ(b[j].contains(b[i].x + 32, b[i].y + 32), i == j);
    }
  }
}

UMBRIEL_TEST(extraGroupsSupportReorderingAndHidingEveryAction) {
  using namespace umbriel;
  auto extra = kDefaultExtraControlOrders;
  const auto custom = parseExtraControlOrder(0, {"fullscreen", "cycle_height", "maximize"});
  CHECK(custom.has_value());
  if (!custom) return;
  extra[0] = *custom;
  extra[1].clear();
  extra[2] = {CloseWindow};
  const auto groups = parseControlGroupOrder({"window_close", "window_size"});
  CHECK(groups.has_value());
  if (!groups) return;
  const auto boxes = overviewControlBoxes(
      {0, 0, 400, 200}, NavigationAnchor::TopLeft, 32, 4, 0, 0, 0, true, false,
      kDefaultNavigationGridOrder, kDefaultNavigationGridOrder, *groups, 12, 20, {}, extra
  );
  CHECK(boxes.has_value());
  if (!boxes) return;
  const auto& b = *boxes;
  CHECK_EQ(b[CloseWindow].x, 0);
  CHECK_EQ(b[Fullscreen].x, 44);
  CHECK_EQ(b[CycleHeight].x, 80);
  CHECK_EQ(b[Maximize].x, 44);
  CHECK_EQ(b[Maximize].y, 36);
  CHECK_EQ(b[KillWindow].width, 0);
  CHECK_EQ(b[CycleWidth].width, 0);
  CHECK_EQ(b[ToggleFloating].width, 0);
  CHECK_EQ(b[0].width, 0);
  CHECK(!parseExtraControlOrder(0, {"fullscreen", "fullscreen"}));
  CHECK(!parseExtraControlOrder(0, {"force_kill"}));
  CHECK(!parseExtraControlOrder(0, {"unknown"}));
  CHECK(parseExtraControlOrder(2, {}).has_value());
  CHECK(!parseControlGroupOrder({"window_size", "window_size"}));
}

int main() { return RUN_TESTS(); }

namespace {
  struct CaptionTestSize { int logicalWidth; int logicalHeight; };

  // Monospace fake measurement: one logical pixel per byte, 10px per line.
  CaptionTestSize measureCaption(const std::string& text, int limit, bool ellipsize) {
    if (ellipsize) {
      return {std::min(static_cast<int>(text.size()), limit), 10};
    }
    int height = 0;
    int width = 0;
    size_t start = 0;
    do {
      const auto end = text.find('\n', start);
      const int count = static_cast<int>((end == std::string::npos ? text.size() : end) - start);
      width = std::max(width, std::min(count, limit));
      height += 10 * std::max(1, (count + limit - 1) / limit);
      if (end == std::string::npos) break;
      start = end + 1;
    } while (start <= text.size());
    return {width, height};
  }
}

UMBRIEL_TEST(captionUsesSingleLineWhenAllFieldsFit) {
  const umbriel::CaptionFields fields{"Title: Minecraft", "App ID: minecraft", "State: Fullscreen"};
  const auto layout = umbriel::chooseCaptionLayout(fields, true, 100, 30, measureCaption);
  CHECK_EQ(layout.markup, umbriel::captionSingleLine(fields));
  CHECK(layout.ellipsize);
}

UMBRIEL_TEST(captionUsesMultipleLinesWhenThereIsRoom) {
  const umbriel::CaptionFields fields{"Title: Minecraft", "App ID: minecraft", "State: Fullscreen"};
  const auto layout = umbriel::chooseCaptionLayout(fields, true, 25, 30, measureCaption);
  CHECK_EQ(layout.markup, "Title: Minecraft\nApp ID: minecraft · State: Fullscreen");
  CHECK(!layout.ellipsize);
}

UMBRIEL_TEST(captionPreservesStateWhenTitleIsTooLong) {
  const umbriel::CaptionFields fields{std::string(200, 'a'), "App ID: minecraft", "State: Fullscreen"};
  const auto layout = umbriel::chooseCaptionLayout(fields, true, 25, 10, measureCaption);
  CHECK(layout.markup.starts_with("State: Fullscreen"));
  CHECK(layout.ellipsize);
  const auto noWrap = umbriel::chooseCaptionLayout(fields, false, 25, 100, measureCaption);
  CHECK(noWrap.markup.starts_with("State: Fullscreen"));
  CHECK(noWrap.ellipsize);
}

UMBRIEL_TEST(captionOmitsDisabledFieldsWithoutSeparators) {
  const umbriel::CaptionFields fields{"", "", "State: Floating"};
  CHECK_EQ(umbriel::captionSingleLine(fields), "State: Floating");
  CHECK(umbriel::captionSingleLine({}).empty());
}

UMBRIEL_TEST(captionStateCombinesLayoutMembershipAndPresentation) {
  using umbriel::captionStateText;
  CHECK_EQ(captionStateText({}), "Tiled");
  CHECK_EQ(captionStateText({.floating = true}), "Floating");
  CHECK_EQ(captionStateText({.tabbed = true}), "Tabbed");
  CHECK_EQ(captionStateText({.tabbed = true, .maximizedToEdges = true, .maximized = true}),
      "Tabbed / Maximized to edges");
  CHECK_EQ(captionStateText({.tabbed = true, .maximized = true}), "Tabbed / Maximized");
  CHECK_EQ(captionStateText({.tabbed = true, .fullscreen = true, .maximized = true}), "Tabbed / Fullscreen");
  CHECK_EQ(captionStateText({.floating = true, .minimized = true, .maximized = true}),
      "Floating / Maximized / Minimized");
}

UMBRIEL_TEST(captionScreencastIndicatorIsOptionalAndPrioritized) {
  const umbriel::CaptionFields fields{std::string(200, 'a'), "App ID: minecraft", "State: Fullscreen", "Screencast: Active"};
  CHECK(umbriel::captionSingleLine(fields).ends_with("Screencast: Active"));
  CHECK_EQ(umbriel::captionSingleLine({"", "", "", "Screencast: Active"}), "Screencast: Active");
}
