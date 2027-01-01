#pragma once

#include "config/config.h"
#include "scene/border_rect.h"
#include "scene/surface_blur.h"
#include "scene/surface_shadow.h"

#include <array>
#include <utility>
#include <vector>

struct wlr_scene_border;
struct wlr_scene_tree;
struct wlr_surface;

namespace umbriel {

  // Everything drawn around a view's surface: inner and outer border rings, blur behind the surface, and drop shadow.
  // The shadow container is a child of the view's frame, below its content; a tile's container is instead lent to the
  // workspace's tile shadow layer, so tiles never shadow each other. Holds no reference back to its View: per-view
  // state (content size, corner radius, fade alpha, focus) arrives as arguments.
  class ViewDecoration {
  public:
    // The single node resolves inner and outer colors from one shared curve.
    void ensureBorders(wlr_scene_tree* parent);
    // True only when the normal decoration reserves space. A fullscreen
    // exterior ring is visual only, never a layout inset.
    bool bordersVisible() const;
    wlr_scene_tree* borderTree() const { return m_borderTree; }
    wlr_scene_border* borderNode() const { return m_border; }
    void setBordersEnabled(bool enabled);
    void setFullscreenExterior(bool enabled);
    bool fullscreenExterior() const { return m_fullscreenExterior; }
    void updateBorderGeometry(int contentWidth, int contentHeight, int topExtension);
    // `alpha` premultiplies the border color so a fading view's ring fades with it.
    void setBorderRawColors(const std::array<float, 4>& inner, const std::array<float, 4>& outer, float alpha);
    // [colors.border] with the last applied rule's overrides.
    const Config::Colors::Border& borderColors() const { return m_borderColors; }
    // [appearance] border widths and corner_radius with the last applied rule's overrides.
    int borderWidth() const { return m_borderWidth; }
    int outerBorderWidth() const { return m_outerBorderWidth; }
    int cornerRadius() const { return m_cornerRadius; }
    CornerClip cornerClip() const { return m_cornerClip; }
    int totalBorderWidth() const { return m_borderWidth + m_outerBorderWidth; }
    // Transparent margin a border effect paints into. True when it changed.
    bool setBorderPadding(int padding);
    int borderPadding() const { return m_borderPadding; }
    // True when the drawn ring no longer matches the given content size, i.e. a
    // client commit changed geometry behind the layout's back.
    bool borderGeometryStale(int contentWidth, int contentHeight, int topExtension) const;
    // Copy the border into a close-animation snapshot tree, using its currently drawn straight colors and opacity.
    void snapshotBorders(
        wlr_scene_tree* snapshot, const std::array<float, 4>& innerColor, const std::array<float, 4>& outerColor,
        float opacity, std::vector<BorderSnapshot>& out
    ) const;
    // Take the rule's blur options, border colors, and decoration overrides. True when the ring geometry, corner
    // radius, or shadow switch changed, so the caller redraws them.
    bool applyRule(const ResolvedWindowRule& rule);

    // Blur
    SurfaceBlurOptions blurOptions() const { return m_blurOptions; }
    wlr_scene_blur* blurNode() const { return m_blur.node(); }
    SurfaceBlurOptions popupBlurOptions() const { return m_popupBlurOptions; }
    void updateBlur(
        wlr_scene_tree* tree, wlr_surface* surface, const wlr_box& nodeBox, const wlr_box& geometry,
        fx_corner_radii corners, const wlr_box* clip, float surfaceOpacity, float blurAlpha,
        const SurfaceBlurOptions& options, const ClientBlurRegion& clientBlur = {}
    );
    void hideBlur();
    void setBlurLive(bool live) { m_blur.setLive(live); }

    // Shadow
    void createShadow(wlr_scene_tree* frame);
    // Lend the container to `pool` at the frame's position and visibility, or return it below the frame's content when
    // `pool` is null.
    void poolShadow(wlr_scene_tree* frame, wlr_scene_tree* pool, int x, int y, bool enabled);
    bool shadowPooled() const { return m_shadowPooled; }
    // Only a pooled container needs these; under the frame it inherits both.
    void setShadowPosition(int x, int y);
    bool setShadowFractionalTransform(double x, double y, double scaleX, double scaleY);
    void setShadowEnabled(bool enabled);
    void updateShadow(int contentWidth, int contentHeight, int borderInset, int cornerRadius, int topExtension);
    void hideShadow();
    void setShadowAnimationSource(wlr_scene_node* source) { m_shadow.setAnimationSource(source); }
    // `inPool` places the copy under every window of `parent`, otherwise directly below `source`.
    ShadowSnapshot snapshotShadow(wlr_scene_tree* parent, wlr_scene_node* source, bool inPool) const {
      return m_shadow.snapshot(parent, source, inPool);
    }
    const wlr_scene_shadow* shadowNode() const { return m_shadow.node(); }

    // Shadows follow the full view opacity. Blur follows only transition
    // opacity, otherwise a window rule attenuates the backdrop twice.
    void setAlpha(float decorationAlpha, float blurAlpha);
    // Both effects off, without touching the border ring (unmap path).
    void hideEffects();

  private:
    bool m_bordersEnabled = true;
    bool m_fullscreenExterior = false;
    wlr_scene_tree* m_borderTree = nullptr;
    wlr_scene_border* m_border = nullptr;
    Config::Colors::Border m_borderColors = config().colors.border;
    int m_fullscreenBorderWidth = config().appearance.borderWidth;
    int m_fullscreenOuterWidth = config().appearance.outerBorderWidth;
    int m_borderWidth = config().appearance.frameWidths().inner;
    int m_outerBorderWidth = config().appearance.frameWidths().outer;
    int m_cornerRadius = config().appearance.cornerRadius;
    CornerClip m_cornerClip = config().appearance.cornerClip;
    int m_borderPadding = 0;
    std::optional<bool> m_ruleShadow;
    SurfaceBlur m_blur;
    SurfaceBlurOptions m_blurOptions;
    SurfaceBlurOptions m_popupBlurOptions;
    SurfaceShadow m_shadow;
    wlr_scene_tree* m_shadowContainer = nullptr;
    bool m_shadowPooled = false;
  };

} // namespace umbriel
