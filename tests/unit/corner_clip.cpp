#include "check.h"
#include "view/corner_clip.h"

#include <algorithm>
#include <cmath>

using namespace umbriel;

UMBRIEL_TEST(squareFrameUsesMinimumAtDiagonal) {
  CHECK_EQ(minimumSquareFrameWidth(14, 1), 5);
  CHECK_EQ(minimumSquareFrameWidth(14, 2), 6);
  CHECK_EQ(minimumSquareFrameWidth(14, 4), 7);
  CHECK_EQ(minimumSquareFrameWidth(0, 4), 4);
  CHECK_EQ(minimumSquareFrameWidth(2, 4), 4);
  const auto clearance = [](int radius, int thickness) {
    return radius - std::sqrt(2.0) * std::max(0, radius - thickness);
  };
  for (int radius = 0; radius <= 100; ++radius) {
    for (int minimum = 0; minimum <= 100; ++minimum) {
      const int width = minimumSquareFrameWidth(radius, minimum);
      CHECK(width >= minimum);
      // If the corner is already past the arc, the straight edge is the limiting thickness.
      if (radius > minimum) {
        CHECK(clearance(radius, width) >= minimum - 0.000001);
        CHECK(width == minimum || clearance(radius, width - 1) < minimum + 0.000001);
      }
    }
  }
}

UMBRIEL_TEST(outerBandRetainsItsNominalThickness) {
  const auto widths = cornerFrameWidths(14, 2, 3, CornerClip::Border);
  CHECK_EQ(widths.outer, 3);
  CHECK_EQ(widths.inner, 5);
  CHECK_EQ(widths.total(), 8);
  const auto outerOnly = cornerFrameWidths(14, 0, 2, CornerClip::Border);
  CHECK_EQ(outerOnly.inner, 0);
  CHECK_EQ(outerOnly.outer, 6);
  CHECK_EQ(cornerFrameWidths(14, 0, 0, CornerClip::Border).total(), 0);
  CHECK_EQ(cornerFrameWidths(14, 2, 3, CornerClip::Content).total(), 5);
}

UMBRIEL_TEST(constrainedPreviewReducesRadiusBeforeClippingContent) {
  CHECK_EQ(fittingSquareFrameRadius(6, 2, 4), 6);
  CHECK_EQ(fittingSquareFrameRadius(6, 2, 3), 5);
  CHECK_EQ(fittingSquareFrameRadius(100, 4, 4), 4);
  CHECK_EQ(fittingSquareFrameRadius(100, 0, 0), 0);
}

int main() { return RUN_TESTS(); }
