#include "view/border_ring.h"

namespace umbriel {

  BorderRing
  makeBorderRing(
      int contentWidth, int contentHeight, int outerRadius, int innerWidth, int outerWidth, int padding, CornerClip clip
  ) {
    const int thickness = innerWidth + outerWidth;
    // One transparent logical pixel gives fractional outer coverage a fragment
    // to land in instead of clipping it at the scene box.
    const int renderMargin = thickness > 0 ? 1 : 0;
    const int extent = thickness + renderMargin + (padding > 0 ? padding : 0);
    if (clip == CornerClip::Border) {
      // The widths may have been rounded while shrinking or projecting a snapshot. Clamp the radius to a shape
      // that contains the complete square hole, even at those intermediate sizes.
      outerRadius = fittingSquareFrameRadius(outerRadius, 0, thickness);
      if (thickness == 0) {
        outerRadius = 0;
      }
    }
    const int innerRadius = clip == CornerClip::Border ? 0 : nestedRadius(outerRadius, thickness);
    const int seamRadius = clip == CornerClip::Border
        ? (innerWidth > 0 ? fittingSquareFrameRadius(std::max(0, outerRadius - outerWidth), 0, innerWidth) : 0)
        : nestedRadius(outerRadius, outerWidth);
    return {
        .box = {-extent, -extent, contentWidth + 2 * extent, contentHeight + 2 * extent},
        .hole = {extent, extent, contentWidth, contentHeight},
        .inner = corner_radii_new(innerRadius, innerRadius, innerRadius, innerRadius),
        .seam = corner_radii_new(seamRadius, seamRadius, seamRadius, seamRadius),
        .outer = corner_radii_new(outerRadius, outerRadius, outerRadius, outerRadius),
    };
  }

} // namespace umbriel
