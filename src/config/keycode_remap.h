#pragma once

#include <algorithm>
#include <cstdint>
#include <linux/input-event-codes.h>
#include <string_view>
#include <vector>

namespace umbriel {
  struct KeycodeRemap {
    uint32_t from;
    uint32_t to;
    bool operator==(const KeycodeRemap&) const = default;
  };

  inline uint32_t namedRemapKeycode(std::string_view name) {
    if (name == "KEY_CAPSLOCK") {
      return KEY_CAPSLOCK;
    }
    if (name == "KEY_ENTER") {
      return KEY_ENTER;
    }
    if (name == "KEY_BACKSPACE") {
      return KEY_BACKSPACE;
    }
    if (name == "KEY_DELETE") {
      return KEY_DELETE;
    }
    return KEY_RESERVED;
  }

  inline uint32_t remapKeycode(const std::vector<KeycodeRemap>& remaps, uint32_t code) {
    const auto match = std::ranges::find(remaps, code, &KeycodeRemap::from);
    return match != remaps.end() ? match->to : code;
  }
} // namespace umbriel
