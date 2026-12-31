#pragma once

#include <algorithm>
#include <cmath>

namespace umbriel {

  struct WallpaperTileRange {
    int before = 0;
    int after = 0;
  };

  // Number of complete image tiles needed on each side of a centered preview.
  // The scene clips these tiles to the band. The configured zoom is at least 0.1;
  // the generous cap also bounds allocations through any animation overshoot.
  inline WallpaperTileRange wallpaperTileRange(double start, double extent, double limit) {
    if (!(extent > 0) || !(limit > 0) || !std::isfinite(start) || !std::isfinite(extent) || !std::isfinite(limit)) {
      return {};
    }
    return {
        .before = static_cast<int>(std::clamp(std::ceil(start / extent), 0.0, 32.0)),
        .after = static_cast<int>(std::clamp(std::ceil((limit - start - extent) / extent), 0.0, 32.0)),
    };
  }

} // namespace umbriel
