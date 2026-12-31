#include "check.h"
#include "overview/preview_frame_spacing.h"
#include "view/corner_clip.h"

#include <cmath>

using namespace umbriel;

namespace {
  struct FittedFrame {
    double width, height;
  };

  FittedFrame fit(int width, int height, double reserved, int drawn) {
    const double localScale = previewFrameContentScale(width, height, reserved, drawn);
    const int fittedWidth = std::max(1, static_cast<int>(std::lround(width * localScale)));
    const int fittedHeight = std::max(1, static_cast<int>(std::lround(height * localScale)));
    const double presentationScale =
        previewFramePresentationScale(width, height, fittedWidth, fittedHeight, reserved, drawn);
    return {
        width * presentationScale * (1.0 + 2.0 * drawn / fittedWidth),
        height * presentationScale * (1.0 + 2.0 * drawn / fittedHeight),
    };
  }
}

UMBRIEL_TEST(fullscreenPreviewRingDoesNotConsumeNeighbourGap) {
  constexpr int width = 1024, height = 576;
  constexpr int border = minimumSquareFrameWidth(6, 2);
  constexpr double scaledGap = 4;
  CHECK_EQ(border, 4);
  const FittedFrame frame = fit(width, height, 0, border);
  CHECK(frame.width <= width + 0.000001);
  CHECK(frame.height <= height + 0.000001);
  // With the adjacent frame starting at the original 4px gap, the new fullscreen rim cannot touch it.
  CHECK(width + scaledGap - (width + frame.width) / 2.0 >= scaledGap - 0.000001);
}

UMBRIEL_TEST(roundedNormalPreviewFramesDoNotConsumeNeighbourGap) {
  constexpr double reserved = 7 * 0.4;
  constexpr int drawn = minimumSquareFrameWidth(6, 2);
  const auto left = fit(640, 576, reserved, drawn);
  const auto right = fit(420, 576, reserved, drawn);
  CHECK(left.width <= 640 + 2 * reserved + 0.000001);
  CHECK(right.width <= 420 + 2 * reserved + 0.000001);
  constexpr double centers = (640 + 420) / 2.0 + 2 * reserved + 4.0;
  CHECK(centers - (left.width + right.width) / 2.0 >= 4.0 - 0.000001);
}

UMBRIEL_TEST(noExcessLeavesDesktopGeometryUnchanged) {
  CHECK_EQ(previewFrameContentScale(2560, 1440, 7, 7), 1.0);
  CHECK_EQ(previewFramePresentationScale(2560, 1440, 2560, 1440, 7, 7), 1.0);
  CHECK_EQ(previewFrameContentScale(1024, 576, 0, 0), 1.0);
  CHECK_EQ(previewFramePresentationScale(1024, 576, 1024, 576, 0, 0), 1.0);
}

UMBRIEL_TEST(fractionalRoundingNeverLetsFrameExceedOriginalFootprint) {
  for (int w : {1, 2, 7, 19, 127, 711, 1024}) {
    for (int h : {1, 5, 23, 576, 1024}) {
      for (int drawn : {1, 2, 4, 12}) {
        for (double reserved : {0.0, 0.4, 1.2, 2.8}) {
          if (drawn <= reserved) {
            continue;
          }
          const auto frame = fit(w, h, reserved, drawn);
          CHECK(frame.width <= w + 2 * reserved + 0.000001);
          CHECK(frame.height <= h + 2 * reserved + 0.000001);
          CHECK(frame.width > 0);
          CHECK(frame.height > 0);
        }
      }
    }
  }
}

int main() { return RUN_TESTS(); }
