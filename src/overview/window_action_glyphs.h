#pragma once

#include <cairo.h>
#include <initializer_list>

namespace umbriel::overview_glyphs {
  // All coordinates are relative to the center of a unit-sized button. Use
  // the caller's source color, including its alpha, for every part of a glyph.
  inline void line(cairo_t* cr, double x1, double y1, double x2, double y2) {
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
  }

  inline void window(cairo_t* cr, double x, double y, double width, double height, double titleHeight) {
    cairo_rectangle(cr, x, y, width, height);
    line(cr, x, y + titleHeight, x + width, y + titleHeight);
    cairo_stroke(cr);
  }

  inline void cornerBrackets(cairo_t* cr, double edge, double inner) {
    for (const double x : {-1.0, 1.0}) {
      for (const double y : {-1.0, 1.0}) {
        cairo_move_to(cr, x * inner, y * edge);
        cairo_line_to(cr, x * edge, y * edge);
        cairo_line_to(cr, x * edge, y * inner);
      }
    }
    cairo_stroke(cr);
  }

  inline void maximize(cairo_t* cr) {
    cairo_save(cr);
    // The usual minimize / maximize / close decoration symbols, with the
    // maximize square much larger, thicker and brighter than its neighbors.
    cairo_push_group(cr);
    cairo_set_line_width(cr, 0.045);
    line(cr, -0.39, 0.0, -0.25, 0.0);
    line(cr, 0.27, -0.065, 0.39, 0.065);
    line(cr, 0.39, -0.065, 0.27, 0.065);
    cairo_stroke(cr);
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, 0.55);
    cairo_restore(cr);

    cairo_save(cr);
    cairo_set_line_width(cr, 0.072);
    cairo_rectangle(cr, -0.145, -0.145, 0.29, 0.29);
    cairo_stroke(cr);
    cairo_restore(cr);
  }

  inline void maximizeEdges(cairo_t* cr) {
    cairo_save(cr);
    // Quiet outer boundaries, a decorated client, then four arrows reaching
    // from the client toward the edges. This is not the fullscreen corners.
    cairo_push_group(cr);
    cairo_set_line_width(cr, 0.037);
    cornerBrackets(cr, 0.40, 0.26);
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, 0.55);
    cairo_restore(cr);

    cairo_save(cr);
    cairo_set_line_width(cr, 0.045);
    window(cr, -0.17, -0.17, 0.34, 0.34, 0.095);
    for (int i = 0; i < 4; ++i) {
      cairo_save(cr);
      cairo_rotate(cr, i * 1.5707963267948966);
      line(cr, 0.0, -0.22, 0.0, -0.40);
      cairo_move_to(cr, -0.065, -0.335);
      cairo_line_to(cr, 0.0, -0.40);
      cairo_line_to(cr, 0.065, -0.335);
      cairo_stroke(cr);
      cairo_restore(cr);
    }
    cairo_restore(cr);
  }

  inline void fullscreen(cairo_t* cr) {
    cairo_save(cr);
    cairo_set_line_width(cr, 0.055);
    cornerBrackets(cr, 0.37, 0.16);

    // Vector lettering, not a font or a keybinding label. F11 is the familiar
    // fullscreen convention and must look identical with any desktop font.
    cairo_set_line_width(cr, 0.038);
    line(cr, -0.22, 0.12, -0.22, -0.12);
    line(cr, -0.22, -0.12, -0.095, -0.12);
    line(cr, -0.22, -0.01, -0.125, -0.01);
    for (const double x : {0.015, 0.19}) {
      cairo_move_to(cr, x - 0.045, -0.07);
      cairo_line_to(cr, x, -0.12);
      cairo_line_to(cr, x, 0.12);
      line(cr, x - 0.045, 0.12, x + 0.045, 0.12);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
  }

  inline void toggleFloating(cairo_t* cr) {
    cairo_save(cr);
    cairo_push_group(cr);
    cairo_set_line_width(cr, 0.043);
    // Two tiled clients remain visible behind an independent floating client.
    window(cr, -0.39, -0.30, 0.36, 0.60, 0.10);
    window(cr, 0.03, -0.30, 0.36, 0.60, 0.10);
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, 0.68);
    cairo_restore(cr);

    cairo_save(cr);
    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_rectangle(cr, -0.27, -0.25, 0.54, 0.42);
    cairo_fill(cr);
    cairo_restore(cr);
    cairo_set_line_width(cr, 0.058);
    window(cr, -0.235, -0.215, 0.47, 0.35, 0.105);
    cairo_restore(cr);
  }

  inline void forceKill(cairo_t* cr) {
    cairo_save(cr);
    cairo_set_line_width(cr, 0.058);
    // A skull clearly distinguishes process termination from a polite close.
    // The cranium, cheekbones and square jaw form a single recognizable outline.
    cairo_move_to(cr, -0.19, 0.18);
    cairo_curve_to(cr, -0.33, 0.13, -0.36, 0.02, -0.36, -0.10);
    cairo_curve_to(cr, -0.36, -0.30, -0.21, -0.38, 0.0, -0.38);
    cairo_curve_to(cr, 0.21, -0.38, 0.36, -0.30, 0.36, -0.10);
    cairo_curve_to(cr, 0.36, 0.02, 0.33, 0.13, 0.19, 0.18);
    cairo_line_to(cr, 0.19, 0.34);
    cairo_line_to(cr, -0.19, 0.34);
    cairo_close_path(cr);
    cairo_stroke(cr);

    // Eye sockets, small nose and two jaw/teeth separators remain legible
    // using the same semantic error color at the default 48px button size.
    for (const double x : {-0.135, 0.135}) {
      cairo_new_sub_path(cr);
      cairo_arc(cr, x, -0.075, 0.072, 0.0, 6.283185307179586);
    }
    cairo_fill(cr);
    cairo_move_to(cr, 0.0, 0.055);
    cairo_line_to(cr, -0.045, 0.125);
    cairo_line_to(cr, 0.045, 0.125);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_set_line_width(cr, 0.045);
    line(cr, -0.065, 0.23, -0.065, 0.34);
    line(cr, 0.065, 0.23, 0.065, 0.34);
    cairo_stroke(cr);
    cairo_restore(cr);
  }

  inline void focusFloating(cairo_t* cr) {
    cairo_save(cr);
    cairo_set_line_width(cr, 0.043);
    // Both clients have title bars. Knock out the rear window below the
    // front window, with a transparent halo (not a hardcoded background).
    window(cr, -0.36, -0.32, 0.44, 0.45, 0.10);
    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_rectangle(cr, -0.105, -0.125, 0.49, 0.495);
    cairo_fill(cr);
    cairo_restore(cr);
    window(cr, -0.075, -0.095, 0.435, 0.435, 0.10);

    // Two clockwise curved arrows communicate a focus cycle, as distinct
    // from toggling a single window's floating state.
    cairo_set_line_width(cr, 0.048);
    for (int i = 0; i < 2; ++i) {
      cairo_save(cr);
      cairo_rotate(cr, i * 3.1415926535897932);
      cairo_move_to(cr, 0.15, -0.37);
      cairo_curve_to(cr, 0.34, -0.37, 0.39, -0.30, 0.39, -0.17);
      cairo_move_to(cr, 0.33, -0.23);
      cairo_line_to(cr, 0.39, -0.17);
      cairo_line_to(cr, 0.45, -0.23);
      cairo_stroke(cr);
      cairo_restore(cr);
    }
    cairo_restore(cr);
  }
} // namespace umbriel::overview_glyphs
