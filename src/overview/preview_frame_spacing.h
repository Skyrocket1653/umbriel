#pragma once

#include <algorithm>

namespace umbriel {

  // A desktop projection reserves the live exterior border, not the extra thickness of an overview
  // frame. Keep the original outer footprint by fitting the entire mirror into it, rather than clipping
  // client pixels or moving the neighbouring cards. Dimensions are in preview-local logical pixels.
  inline double previewFrameContentScale(int width, int height, double reserved, int drawn) {
    const double excess = std::max(0.0, drawn - reserved);
    return std::min(
        std::max(1.0, width - 2.0 * excess) / std::max(1, width),
        std::max(1.0, height - 2.0 * excess) / std::max(1, height)
    );
  }

  // Compensate for rounding the fitted local content size before the fractional scene transform.
  // Choose one scale for both axes to preserve the original aspect ratio. A ring of 'drawn' local
  // pixels scales with the card, so constrain the projected outer edges rather than the content edges.
  inline double previewFramePresentationScale(
      int originalWidth, int originalHeight, int fittedWidth, int fittedHeight, double reserved, int drawn
  ) {
    const auto axis = [reserved, drawn](int original, int fitted) {
      return (original + 2.0 * reserved) / original * fitted / (fitted + 2.0 * drawn);
    };
    return std::min({1.0, axis(originalWidth, fittedWidth), axis(originalHeight, fittedHeight)});
  }

  // For a full-height/width strip lane, fit the *projected outer edges*, not an
  // independently rounded content box. The perpendicular axis may use workspace
  // band padding; the primary axis must never consume the neighbouring gap.
  // An optional extension is the title bar above the content on the Y axis.
  inline double previewFrameAxisLocalScale(
      double projectedContent, int localContent, double targetOuter, int drawn, int extension = 0
  ) {
    return std::max(1.0, targetOuter * localContent / projectedContent - 2.0 * drawn)
        / (localContent + extension);
  }

  inline double previewFrameAxisPresentationScale(
      double projectedContent, int fittedContent, double targetOuter, int drawn, int extension = 0
  ) {
    return targetOuter * fittedContent / (projectedContent * (fittedContent + 2.0 * drawn + extension));
  }

} // namespace umbriel
