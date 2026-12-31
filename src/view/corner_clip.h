#pragma once

#include <algorithm>

namespace umbriel {
  enum class CornerClip { Content, Border };

  struct FrameWidths {
    int inner = 0;
    int outer = 0;
    constexpr int total() const { return inner + outer; }
  };

  // With a square content corner inset t from both outer edges, the distance to the circular arc is
  // r - sqrt(2) * (r - t). Require this to be at least minimum (in addition to the straight-edge minimum).
  // Integer arithmetic finds the smallest fitting width without floating point rounding at exact boundaries.
  constexpr int minimumSquareFrameWidth(int radius, int minimum) {
    if (radius <= minimum) {
      return std::max(0, minimum);
    }
    int width = minimum;
    const int remaining = radius - minimum;
    while (width < radius && 2 * (radius - width) * (radius - width) > remaining * remaining) {
      ++width;
    }
    return width;
  }

  constexpr FrameWidths cornerFrameWidths(int radius, int inner, int outer, CornerClip clip) {
    if (clip == CornerClip::Content || inner + outer == 0) {
      return {inner, outer};
    }
    // A circular inset seam keeps the outer band's width constant. Only the band touching square content needs
    // extra straight-edge thickness. If only an outer band exists, apply the same rule to that band.
    if (inner > 0) {
      return {minimumSquareFrameWidth(std::max(0, radius - outer), inner), outer};
    }
    return {0, minimumSquareFrameWidth(radius, outer)};
  }

  // A constrained preview cannot grow past the available gap. If necessary reduce the outer radius rather than
  // clipping the content or violating the requested minimum at the corners.
  constexpr int fittingSquareFrameRadius(int radius, int minimum, int available) {
    while (radius > 0 && minimumSquareFrameWidth(radius, minimum) > available) {
      --radius;
    }
    return radius;
  }
} // namespace umbriel
