#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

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
  enum class ControlGroup {
    Navigation, MoveWindow, NavigateWorkspace, ReorderWorkspace, CreateWorkspace, CreateAndMove,
    WindowSize, WindowLayout, WindowClose, WorkspaceManage,
  };
  using ControlGroupOrder = std::vector<ControlGroup>;
  inline const ControlGroupOrder kDefaultControlGroupOrder{
      ControlGroup::Navigation, ControlGroup::MoveWindow, ControlGroup::WindowSize, ControlGroup::WindowLayout,
      ControlGroup::WindowClose, ControlGroup::NavigateWorkspace, ControlGroup::ReorderWorkspace,
      ControlGroup::CreateWorkspace, ControlGroup::CreateAndMove, ControlGroup::WorkspaceManage,
  };
  inline constexpr std::array<std::string_view, 10> kControlGroupNames{
      "navigate_window", "move_window", "navigate_workspace", "reorder_workspace", "create_workspace", "create_and_move",
      "window_size", "window_layout", "window_close", "workspace_manage",
  };
  inline std::optional<ControlGroupOrder> parseControlGroupOrder(const std::vector<std::string_view>& names) {
    ControlGroupOrder order;
    std::array<bool, kControlGroupNames.size()> seen{};
    for (const auto name : names) {
      auto found = std::find(kControlGroupNames.begin(), kControlGroupNames.end(), name);
      if (found == kControlGroupNames.end() || seen[found - kControlGroupNames.begin()]) {
        return std::nullopt;
      }
      seen[found - kControlGroupNames.begin()] = true;
      order.push_back(static_cast<ControlGroup>(found - kControlGroupNames.begin()));
    }
    return order;
  }

  // Existing IDs are preserved so directional controls and their actions
  // remain stable. New IDs have distinct, configurable group membership.
  enum OverviewManagementControl : size_t {
    CycleWidth = 16, CycleHeight, Maximize, MaximizeEdges, Fullscreen,
    ToggleFloating, ToggleTabbed, FocusFloating, CloseWindow, KillWindow,
    ToggleWorkspaceLayout, DeleteWorkspace, PreviousTab, NextTab, OverviewControlCount,
  };
  inline constexpr size_t kOverviewControlCount = OverviewControlCount;
  inline constexpr std::array<std::string_view, kOverviewControlCount - 4> kManagementActionNames{
      "window-move-or-workspace-up", "window-consume-or-expel-left", "window-move-or-workspace-down",
      "window-consume-or-expel-right", "workspace-previous", "workspace-next", "workspace-move-up", "workspace-move-down",
      "workspace-insert-above", "workspace-insert-below",
      "window-move-to-new-workspace-above", "window-move-to-new-workspace-below",
      "window-cycle-primary-extent", "window-cycle-secondary-extent", "window-toggle-maximize",
      "window-toggle-maximize-to-edges", "window-toggle-fullscreen", "window-toggle-floating",
      "column-toggle-tabbed", "window-focus-switch-floating", "window-close", "window-kill",
      "workspace-set-layout toggle", "workspace-delete", "column-focus-tab-previous", "column-focus-tab-next",
  };
  inline constexpr std::array<std::string_view, kOverviewControlCount - 16> kExtraControlNames{
      "cycle_width", "cycle_height", "maximize", "maximize_to_edges", "fullscreen", "toggle_floating",
      "toggle_tabbed", "focus_floating", "close", "force_kill", "toggle_layout", "delete_workspace", "previous_tab", "next_tab",
  };
  using ExtraControlOrders = std::array<std::vector<size_t>, 4>;
  inline const ExtraControlOrders kDefaultExtraControlOrders{{
      {CycleWidth, Maximize, Fullscreen, CycleHeight, MaximizeEdges},
      {ToggleFloating, NextTab, ToggleTabbed, FocusFloating, PreviousTab},
      {CloseWindow, KillWindow},
      {ToggleWorkspaceLayout, DeleteWorkspace},
  }};
  inline std::optional<std::vector<size_t>> parseExtraControlOrder(size_t group, const std::vector<std::string_view>& names) {
    if (group >= kDefaultExtraControlOrders.size()) {
      return std::nullopt;
    }
    std::vector<size_t> result;
    for (auto name : names) {
      const auto found = std::find(kExtraControlNames.begin(), kExtraControlNames.end(), name);
      if (found == kExtraControlNames.end()) {
        return std::nullopt;
      }
      const size_t id = 16 + static_cast<size_t>(found - kExtraControlNames.begin());
      const auto& allowed = kDefaultExtraControlOrders[group];
      if (std::find(allowed.begin(), allowed.end(), id) == allowed.end()
          || std::find(result.begin(), result.end(), id) != result.end()) {
        return std::nullopt;
      }
      result.push_back(id);
    }
    return result;
  }

  inline std::optional<std::array<NavigationBox, kOverviewControlCount>> overviewControlBoxes(
      NavigationBox area, NavigationAnchor anchor, int size, int gap, int margin, int customX, int customY,
      bool management, bool createAndMove, const NavigationGridOrder& focusOrder,
      const NavigationGridOrder& moveOrder, const ControlGroupOrder& groupOrder,
      int groupGap = 12, int sectionGap = 20, const std::array<bool, 4>& reversePairs = {},
      const ExtraControlOrders& extraOrders = kDefaultExtraControlOrders
  ) {
    const auto directional = [](ControlGroup group) {
      return group == ControlGroup::Navigation || group == ControlGroup::MoveWindow;
    };
    const auto extra = [](ControlGroup group) { return group >= ControlGroup::WindowSize; };
    const auto extraIndex = [](ControlGroup group) { return static_cast<size_t>(group) - static_cast<size_t>(ControlGroup::WindowSize); };
    const auto windowSection = [&](ControlGroup group) {
      return directional(group) || (extra(group) && group != ControlGroup::WorkspaceManage);
    };
    const auto visible = [&](ControlGroup group) {
      return (group == ControlGroup::Navigation || (management && (group != ControlGroup::CreateAndMove || createAndMove)))
          && (!extra(group) || !extraOrders[extraIndex(group)].empty());
    };
    const auto spacing = [&](ControlGroup preceding, ControlGroup following) {
      return windowSection(preceding) == windowSection(following) ? groupGap : sectionGap;
    };
    const auto columns = [&](ControlGroup group) {
      return directional(group) ? 2 : extra(group) ? static_cast<int>((extraOrders[extraIndex(group)].size() + 1) / 2) : 1;
    };
    const auto groupWidth = [&](ControlGroup group) {
      const int cols = columns(group);
      return cols * size + (cols - 1) * gap;
    };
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
    if (width == 0) {
      return std::array<NavigationBox, kOverviewControlCount>{};
    }
    const int extraWidth = width - (2 * size + gap);
    const auto origin = navigationControlBoxes(
        {area.x, area.y, area.width - extraWidth, area.height}, anchor, size, gap, margin, customX, customY,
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
      if (directional(group)) {
        const auto& requested = group == ControlGroup::Navigation ? focusOrder : moveOrder;
        const auto& order = validNavigationGridOrder(requested) ? requested : kDefaultNavigationGridOrder;
        const size_t base = group == ControlGroup::Navigation ? 0 : 4;
        for (size_t i = 0; i < order.size(); ++i) {
          boxes[base + static_cast<size_t>(order[i])] = cell(static_cast<int>(i % 2), static_cast<int>(i / 2));
        }
      } else if (extra(group)) {
        const auto& order = extraOrders[extraIndex(group)];
        const size_t cols = static_cast<size_t>(columns(group));
        for (size_t i = 0; i < order.size(); ++i) {
          boxes[order[i]] = cell(static_cast<int>(i % cols), static_cast<int>(i / cols));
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
