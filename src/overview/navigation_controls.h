#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

namespace umbriel {
  enum class NavigationAnchor { TopLeft, Top, TopRight, Left, Center, Right, BottomLeft, Bottom, BottomRight, Custom };
  enum class NavigationDirection { Up, Left, Down, Right };
  enum class NavigationLayout { Dpad, Grid };
  using NavigationGridOrder = std::array<NavigationDirection, 4>;
  inline constexpr NavigationGridOrder kDefaultNavigationGridOrder{
      NavigationDirection::Up, NavigationDirection::Right, NavigationDirection::Down, NavigationDirection::Left,
  };
  inline constexpr std::array<std::string_view, 4> kNavigationDirectionNames{"up", "left", "down", "right"};

  constexpr bool validNavigationGridOrder(const NavigationGridOrder& order) {
    std::array<bool, 4> seen{};
    for (const auto direction : order) {
      const auto i = static_cast<size_t>(direction);
      if (i >= seen.size() || seen[i]) {
        return false;
      }
      seen[i] = true;
    }
    return true;
  }

  constexpr std::optional<NavigationGridOrder> parseNavigationGridOrder(
      const std::array<std::string_view, 4>& names
  ) {
    NavigationGridOrder order{};
    for (size_t i = 0; i < names.size(); ++i) {
      const auto found = std::find(kNavigationDirectionNames.begin(), kNavigationDirectionNames.end(), names[i]);
      if (found == kNavigationDirectionNames.end()) {
        return std::nullopt;
      }
      order[i] = static_cast<NavigationDirection>(found - kNavigationDirectionNames.begin());
    }
    return validNavigationGridOrder(order) ? std::optional{order} : std::nullopt;
  }

  // Reserve at most a quarter of the existing gap on each side so half the original inter-row gap remains.
  inline double overviewBandPadding(double gap, double zoom, double settledZoom, int layoutGap, int borderWidth) {
    const double progress = std::clamp((1.0 - zoom) / (1.0 - settledZoom), 0.0, 1.0);
    return std::min(gap / 4.0, (layoutGap + std::max(1, borderWidth)) * zoom) * progress;
  }

  struct NavigationBox {
    int x = 0, y = 0, width = 0, height = 0;
    bool contains(double px, double py) const {
      return px >= x && py >= y && px < x + width && py < y + height;
    }
  };

  // Four separate buttons, not a blocking rectangular panel. Coordinates are logical pixels relative to the usable
  // output; absolute custom placement is clamped so the whole control remains reachable after an output resize.
  inline std::optional<std::array<NavigationBox, 4>> navigationControlBoxes(
      NavigationBox area, NavigationAnchor anchor, int size, int gap, int margin, int customX, int customY,
      NavigationLayout layout = NavigationLayout::Grid,
      const NavigationGridOrder& gridOrder = kDefaultNavigationGridOrder
  ) {
    const int columns = layout == NavigationLayout::Grid ? 2 : 3;
    const int width = columns * size + (columns - 1) * gap;
    const int height = 2 * size + gap;
    if (width > area.width || height > area.height) {
      return std::nullopt;
    }
    const int maxX = area.width - width, maxY = area.height - height;
    int x = maxX / 2, y = maxY / 2;
    switch (anchor) {
    case NavigationAnchor::TopLeft:
    case NavigationAnchor::Left:
    case NavigationAnchor::BottomLeft:
      x = margin;
      break;
    case NavigationAnchor::TopRight:
    case NavigationAnchor::Right:
    case NavigationAnchor::BottomRight:
      x = maxX - margin;
      break;
    default:
      break;
    }
    switch (anchor) {
    case NavigationAnchor::TopLeft:
    case NavigationAnchor::Top:
    case NavigationAnchor::TopRight:
      y = margin;
      break;
    case NavigationAnchor::BottomLeft:
    case NavigationAnchor::Bottom:
    case NavigationAnchor::BottomRight:
      y = maxY - margin;
      break;
    default:
      break;
    }
    if (anchor == NavigationAnchor::Custom) {
      x = customX;
      y = customY;
    }
    x = area.x + std::clamp(x, 0, maxX);
    y = area.y + std::clamp(y, 0, maxY);
    const int step = size + gap;
    // Keep the array indexed by NavigationDirection in both layouts so icon
    // orientation, hover state and the action executed on release stay in sync.
    if (layout == NavigationLayout::Grid) {
      const auto& order = validNavigationGridOrder(gridOrder) ? gridOrder : kDefaultNavigationGridOrder;
      std::array<NavigationBox, 4> boxes{};
      for (size_t cell = 0; cell < order.size(); ++cell) {
        const auto direction = static_cast<size_t>(order[cell]);
        boxes[direction] = {
            x + static_cast<int>(cell % 2) * step, y + static_cast<int>(cell / 2) * step, size, size,
        };
      }
      return boxes;
    }
    return std::array<NavigationBox, 4>{
        NavigationBox{x + step, y, size, size}, NavigationBox{x, y + step, size, size},
        NavigationBox{x + step, y + step, size, size}, NavigationBox{x + 2 * step, y + step, size, size},
    };
  }
  enum class ControlGroup { Navigation, MoveWindow, NavigateWorkspace, ReorderWorkspace, CreateWorkspace, CreateAndMove };
  using ControlGroupOrder = std::array<ControlGroup, 6>;
  inline constexpr ControlGroupOrder kDefaultControlGroupOrder{
      ControlGroup::Navigation, ControlGroup::MoveWindow, ControlGroup::NavigateWorkspace, ControlGroup::ReorderWorkspace,
      ControlGroup::CreateWorkspace, ControlGroup::CreateAndMove,
  };
  inline constexpr std::array<std::string_view, 6> kControlGroupNames{
      "navigate_window", "move_window", "navigate_workspace", "reorder_workspace", "create_workspace", "create_and_move",
  };
  constexpr std::optional<ControlGroupOrder> parseControlGroupOrder(const std::array<std::string_view, 6>& names) {
    ControlGroupOrder order{};
    std::array<bool, 6> seen{};
    for (size_t i = 0; i < names.size(); ++i) {
      auto found = std::find(kControlGroupNames.begin(), kControlGroupNames.end(), names[i]);
      if (found == kControlGroupNames.end() || seen[found - kControlGroupNames.begin()]) {
        return std::nullopt;
      }
      seen[found - kControlGroupNames.begin()] = true;
      order[i] = static_cast<ControlGroup>(found - kControlGroupNames.begin());
    }
    return order;
  }

  // First four IDs are focus directions; next four move windows in those same
  // directions; remaining pairs navigate, reorder, insert, or insert and move.
  inline constexpr size_t kOverviewControlCount = 16;
  inline constexpr std::array<std::string_view, 12> kManagementActionNames{
      "window-move-or-workspace-up", "window-consume-or-expel-left", "window-move-or-workspace-down",
      "window-consume-or-expel-right", "workspace-previous", "workspace-next", "workspace-move-up", "workspace-move-down",
      "workspace-insert-above", "workspace-insert-below",
      "window-move-to-new-workspace-above", "window-move-to-new-workspace-below",
  };
  inline std::optional<std::array<NavigationBox, kOverviewControlCount>> overviewControlBoxes(
      NavigationBox area, NavigationAnchor anchor, int size, int gap, int margin, int customX, int customY,
      bool management, bool createAndMove, const NavigationGridOrder& focusOrder,
      const NavigationGridOrder& moveOrder, const ControlGroupOrder& groupOrder,
      int groupGap = 12, int sectionGap = 20, const std::array<bool, 4>& reversePairs = {}
  ) {
    const auto windowSection = [](ControlGroup group) {
      return group == ControlGroup::Navigation || group == ControlGroup::MoveWindow;
    };
    const auto visible = [&](ControlGroup group) {
      return group == ControlGroup::Navigation || (management && (group != ControlGroup::CreateAndMove || createAndMove));
    };
    const auto spacing = [&](ControlGroup preceding, ControlGroup following) {
      return windowSection(preceding) == windowSection(following) ? groupGap : sectionGap;
    };
    const auto groupWidth = [&](ControlGroup group) {
      return windowSection(group) ? 2 * size + gap : size;
    };
    // Size the grid using exactly the same ordered, visible groups and
    // category boundaries that will be laid out below.
    int width = 0;
    std::optional<ControlGroup> previous;
    for (auto group : groupOrder) {
      if (!visible(group)) {
        continue;
      }
      width += (previous ? spacing(*previous, group) : 0) + groupWidth(group);
      previous = group;
    }
    const int height = 2 * size + gap;
    if (width > area.width || height > area.height) {
      return std::nullopt;
    }
    // Reuse the anchor/clamping logic for the whole grid, not the individual groups.
    const int extra = width - (2 * size + gap);
    const auto origin = navigationControlBoxes(
        {area.x, area.y, area.width - extra, area.height}, anchor, size, gap, margin, customX, customY,
        NavigationLayout::Grid
    );
    if (!origin) {
      return std::nullopt;
    }
    const auto start = (*origin)[static_cast<size_t>(NavigationDirection::Up)];
    std::array<NavigationBox, kOverviewControlCount> boxes{};
    int groupX = start.x;
    const int step = size + gap;
    const auto cell = [&](int col, int row) {
      return NavigationBox{groupX + col * step, start.y + row * step, size, size};
    };
    previous.reset();
    for (auto group : groupOrder) {
      if (!visible(group)) {
        continue;
      }
      if (previous) {
        groupX += spacing(*previous, group);
      }
      if (windowSection(group)) {
        const auto& requested = group == ControlGroup::Navigation ? focusOrder : moveOrder;
        const auto& order = validNavigationGridOrder(requested) ? requested : kDefaultNavigationGridOrder;
        const size_t base = group == ControlGroup::Navigation ? 0 : 4;
        for (size_t i = 0; i < order.size(); ++i) {
          boxes[base + static_cast<size_t>(order[i])] = cell(static_cast<int>(i % 2), static_cast<int>(i / 2));
        }
      } else {
        const size_t pair = static_cast<size_t>(group) - 2;
        const size_t base = 8 + 2 * pair;
        boxes[base] = cell(0, reversePairs[pair] ? 1 : 0);
        boxes[base + 1] = cell(0, reversePairs[pair] ? 0 : 1);
      }
      groupX += groupWidth(group);
      previous = group;
    }
    return boxes;
  }
} // namespace umbriel
