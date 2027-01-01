#include "check.h"
#include "overview/window_action_glyphs.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace {
  using Glyph = void (*)(cairo_t*);
  constexpr std::array<Glyph, 6> glyphs{
      umbriel::overview_glyphs::maximize, umbriel::overview_glyphs::maximizeEdges,
      umbriel::overview_glyphs::fullscreen, umbriel::overview_glyphs::focusFloating,
      umbriel::overview_glyphs::toggleFloating, umbriel::overview_glyphs::forceKill,
  };

  std::vector<uint32_t> render(Glyph glyph, int size) {
    cairo_surface_t* surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, size, size);
    cairo_t* cr = cairo_create(surface);
    cairo_scale(cr, size, size);
    cairo_translate(cr, 0.5, 0.5);
    cairo_set_source_rgba(cr, 0.8, 0.3, 0.6, 1.0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    glyph(cr);
    CHECK_EQ(cairo_status(cr), CAIRO_STATUS_SUCCESS);
    // Each glyph must leave the caller's source unchanged.
    double r, g, b, a;
    CHECK_EQ(cairo_pattern_get_rgba(cairo_get_source(cr), &r, &g, &b, &a), CAIRO_STATUS_SUCCESS);
    CHECK_NEAR(r, 0.8, 0.0001);
    CHECK_NEAR(g, 0.3, 0.0001);
    CHECK_NEAR(b, 0.6, 0.0001);
    CHECK_NEAR(a, 1.0, 0.0001);
    cairo_surface_flush(surface);
    const auto* data = cairo_image_surface_get_data(surface);
    const int stride = cairo_image_surface_get_stride(surface);
    std::vector<uint32_t> pixels(static_cast<size_t>(size) * size);
    for (int y = 0; y < size; ++y) {
      std::memcpy(pixels.data() + y * size, data + y * stride, size * sizeof(uint32_t));
    }
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return pixels;
  }
} // namespace

UMBRIEL_TEST(glyphsScaleAndRetainThemeColor) {
  for (const int size : {24, 48, 96}) {
    std::vector<std::vector<uint32_t>> masks;
    for (Glyph glyph : glyphs) {
      auto pixels = render(glyph, size);
      bool drawn = false;
      for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
          const uint32_t pixel = pixels[y * size + x];
          const auto alpha = static_cast<int>(pixel >> 24);
          if (alpha >= 128) {
            drawn = true;
            // ARGB32 is premultiplied; even the dim secondary strokes must
            // remain tinted by the supplied color, rather than a fixed gray.
            CHECK_NEAR(static_cast<int>((pixel >> 16) & 255), alpha * 0.8, 2.0);
            CHECK_NEAR(static_cast<int>((pixel >> 8) & 255), alpha * 0.3, 2.0);
            CHECK_NEAR(static_cast<int>(pixel & 255), alpha * 0.6, 2.0);
          }
          if (size >= 48 && (x == 0 || y == 0 || x == size - 1 || y == size - 1)) {
            CHECK_EQ(alpha, 0);
          }
        }
      }
      CHECK(drawn);
      for (const auto& other : masks) {
        CHECK(pixels != other);
      }
      masks.push_back(std::move(pixels));
    }
  }
}

UMBRIEL_TEST(maximizeEmphasizesTheCenterDecoration) {
  constexpr int size = 48;
  const auto pixels = render(umbriel::overview_glyphs::maximize, size);
  uint32_t center = 0, left = 0, right = 0;
  for (int y = 0; y < size; ++y) {
    for (int x = 0; x < size; ++x) {
      const auto alpha = pixels[y * size + x] >> 24;
      auto& peak = x < size * 3 / 10 ? left : x >= size * 7 / 10 ? right : center;
      peak = std::max(peak, alpha);
    }
  }
  CHECK(center > 220);
  CHECK(left > 50 && left < center * 0.65);
  CHECK(right > 50 && right < center * 0.65);
}

int main() { return RUN_TESTS(); }
