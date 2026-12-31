#pragma once

#include <algorithm>
#include <array>
#include <optional>

namespace umbriel {
  enum class NavigationAnchor { TopLeft, Top, TopRight, Left, Center, Right, BottomLeft, Bottom, BottomRight, Custom };
  enum class NavigationDirection { Up, Left, Down, Right };
  enum class NavigationLayout { Dpad, Grid };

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
      NavigationLayout layout = NavigationLayout::Dpad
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
      return std::array<NavigationBox, 4>{
          NavigationBox{x, y, size, size}, NavigationBox{x, y + step, size, size},
          NavigationBox{x + step, y + step, size, size}, NavigationBox{x + step, y, size, size},
      };
    }
    return std::array<NavigationBox, 4>{
        NavigationBox{x + step, y, size, size}, NavigationBox{x, y + step, size, size},
        NavigationBox{x + step, y + step, size, size}, NavigationBox{x + 2 * step, y + step, size, size},
    };
  }
} // namespace umbriel
