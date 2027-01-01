#pragma once

#include <initializer_list>
#include <string>
#include <string_view>

namespace umbriel {

  struct CaptionWindowState {
    bool floating = false;
    bool tabbed = false;
    bool minimized = false;
    bool fullscreen = false;
    bool maximizedToEdges = false;
    bool maximized = false;
  };

  // Layout membership is independent of the current extent and visibility. Do not
  // repeat the ordinary maximized state when an edge-maximized client also reports it.
  inline std::string captionStateText(const CaptionWindowState& state) {
    std::string text = state.floating ? "Floating" : state.tabbed ? "Tabbed" : "Tiled";
    if (state.fullscreen) {
      text += " / Fullscreen";
    } else if (state.maximizedToEdges) {
      text += " / Maximized to edges";
    } else if (state.maximized) {
      text += " / Maximized";
    }
    if (state.minimized) {
      text += " / Minimized";
    }
    return text;
  }

  struct CaptionFields {
    std::string title;
    std::string appId;
    std::string state;
    std::string screencast{};
  };

  inline std::string joinCaptionFields(std::initializer_list<std::string_view> fields, std::string_view separator) {
    std::string result;
    for (const auto field : fields) {
      if (field.empty()) {
        continue;
      }
      if (!result.empty()) {
        result += separator;
      }
      result += field;
    }
    return result;
  }

  inline std::string captionSingleLine(const CaptionFields& fields) {
    return joinCaptionFields({fields.title, fields.appId, fields.state, fields.screencast}, " · ");
  }

  struct CaptionLayout {
    std::string markup;
    bool ellipsize = true;
  };

  // Measure returns the logical width and height of a Pango markup string. The fit
  // policy is independent of the renderer so small-card fallbacks can be tested.
  template <typename Measure>
  CaptionLayout chooseCaptionLayout(
      const CaptionFields& fields, bool wrap, int maxWidth, int maxHeight, Measure measure
  ) {
    const auto single = captionSingleLine(fields);
    if (single.empty()) {
      return {};
    }
    // A Pango measurement with a generous width approximates the uncut line.
    const auto uncut = measure(single, 1 << 16, true);
    if (uncut.logicalWidth <= maxWidth && uncut.logicalHeight <= maxHeight) {
      return {single, true};
    }
    if (wrap) {
      const auto metadata = joinCaptionFields({fields.appId, fields.state, fields.screencast}, " · ");
      const auto stacked = joinCaptionFields({fields.title, metadata}, "\n");
      const auto separated = joinCaptionFields({fields.title, fields.appId, fields.state, fields.screencast}, "\n");
      for (const auto* candidate : {&stacked, &separated, &single}) {
        const auto size = measure(*candidate, maxWidth, false);
        if (size.logicalWidth <= maxWidth && size.logicalHeight <= maxHeight) {
          return {*candidate, false};
        }
      }
    }
    // If even a wrapped caption cannot fit, keep the state at the beginning
    // instead of letting a long title push the most useful status off the card.
    return {joinCaptionFields({fields.screencast, fields.state, fields.title, fields.appId}, " · "), true};
  }

} // namespace umbriel
