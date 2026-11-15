// `umbriel config schema` prints what the registry declares. Values a declaration states by hand, rather than taking
// from the field it reads, must agree with the reader.

#include "check.h"
#include "config/config.h"
#include "config/config_registry.h"
#include "config/schema.h"
#include "core/log.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

using umbriel::registry::Descriptions;
using umbriel::registry::KeyDescription;

namespace {

  const std::filesystem::path& configPath() {
    static const std::filesystem::path path =
        std::filesystem::temp_directory_path() / ("umbriel-config-schema-" + std::to_string(getpid()) + ".toml");
    return path;
  }

  struct Loaded {
    umbriel::Config config;
    std::vector<std::string> messages;
  };

  Loaded load(const toml::table& document) {
    {
      std::ofstream out(configPath());
      out << document;
    }
    umbriel::loadConfig(configPath().c_str());
    Loaded loaded{.config = umbriel::config(), .messages = {}};
    for (const auto& diagnostic : umbriel::configDiagnostics()) {
      loaded.messages.push_back(diagnostic.message);
    }
    std::filesystem::remove(configPath());
    return loaded;
  }

  // Store a JSON scalar or array of scalars in `parent` under `key`.
  template <typename Parent, typename Key> void put(Parent& parent, Key&& key, const nlohmann::ordered_json& value) {
    const auto store = [&](auto&& node) {
      if constexpr (std::is_same_v<Parent, toml::array>) {
        parent.push_back(std::forward<decltype(node)>(node));
      } else {
        parent.insert_or_assign(std::forward<Key>(key), std::forward<decltype(node)>(node));
      }
    };
    if (value.is_boolean()) {
      store(value.get<bool>());
    } else if (value.is_number_integer()) {
      store(value.get<int64_t>());
    } else if (value.is_number()) {
      store(value.get<double>());
    } else if (value.is_string()) {
      store(value.get<std::string>());
    } else {
      toml::array array;
      for (const auto& item : value) {
        put(array, 0, item);
      }
      store(std::move(array));
    }
  }

  // The key a schema path names, in a document of its own. `name[]` becomes a one-entry array and `<name>` a sample
  // name; `concrete` receives the path as diagnostics spell it.
  toml::table documentSetting(std::string_view path, const nlohmann::ordered_json& value, std::string& concrete) {
    toml::table document;
    toml::table* current = &document;
    std::string_view rest = path;
    std::string previous;
    concrete.clear();
    while (true) {
      const size_t dot = rest.find('.');
      std::string segment(rest.substr(0, dot));
      const bool last = dot == std::string_view::npos;
      const bool entry = segment.ends_with("[]");
      if (entry) {
        segment.resize(segment.size() - 2);
      }
      if (segment == "<name>") {
        segment = previous == "keybinds" ? "Super+Return" : "sample";
      }
      concrete += (concrete.empty() ? "" : ".") + segment + (entry ? "[0]" : "");
      if (last) {
        put(*current, segment, value);
        return document;
      }
      if (entry) {
        current->insert_or_assign(segment, toml::array{toml::table{}});
        current = current->get(segment)->as_array()->get(0)->as_table();
      } else {
        current = current->insert(segment, toml::table{}).first->second.as_table();
      }
      previous = segment;
      rest = rest.substr(dot + 1);
    }
  }

  bool familyPath(std::string_view path) { return path.contains("[]") || path.contains("<name>"); }

  std::string joined(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& line : lines) {
      out += "\n    " + line;
    }
    return out;
  }

} // namespace

// Every stated default, written into a config, draws no diagnostic and loads as the built-in value.
UMBRIEL_TEST(statedDefaultsLoadAsTheBuiltInValues) {
  const Descriptions builtIn = umbriel::registry::describeConfig(umbriel::Config{});
  toml::table document;
  int written = 0;
  for (const KeyDescription& key : builtIn) {
    if (key.defaultValue.is_null() || familyPath(key.path)) {
      continue;
    }
    std::string concrete;
    const toml::table single = documentSetting(key.path, key.defaultValue, concrete);
    // Merge the single setting into one document.
    toml::table* target = &document;
    const toml::table* source = &single;
    while (true) {
      const auto [name, node] = *source->begin();
      if (const toml::table* nested = node.as_table()) {
        target = target->insert(name, toml::table{}).first->second.as_table();
        source = nested;
        continue;
      }
      target->insert_or_assign(name, node);
      break;
    }
    ++written;
  }
  CHECK(written > 100);

  const Loaded loaded = load(document);
  if (!loaded.messages.empty()) {
    umbriel::test::reportFailure(__FILE__, __LINE__, "stated defaults draw diagnostics:" + joined(loaded.messages));
  }
  const Descriptions reloaded = umbriel::registry::describeConfig(loaded.config);
  CHECK_EQ(reloaded.size(), builtIn.size());
  for (size_t index = 0; index < builtIn.size() && index < reloaded.size(); ++index) {
    if (reloaded[index].defaultValue != builtIn[index].defaultValue) {
      umbriel::test::reportFailure(
          __FILE__, __LINE__,
          std::format(
              "{} states {} but loads as {}", builtIn[index].path, builtIn[index].defaultValue.dump(),
              reloaded[index].defaultValue.dump()
          )
      );
    }
  }
  // A default a declaration states by hand is checked by the config it loads into, not by describing that config
  // back through the same declaration. Colors are compared above: a built-in color is not an exact n/255.
  umbriel::Config withDefaults = loaded.config;
  const umbriel::Config empty = load(toml::table{}).config;
  withDefaults.colors = empty.colors;
  CHECK(withDefaults == empty);
}

// The JSON a tool caches by revision: fixed root keys, one entry per path in sorted order, integer bounds for integer
// keys, and no default where a key has none.
UMBRIEL_TEST(jsonIsSortedAndTyped) {
  const auto json = nlohmann::ordered_json::parse(
      umbriel::configSchemaJson(umbriel::registry::describeConfig(umbriel::Config{}), "0.1.0", std::nullopt)
  );
  std::vector<std::string> roots;
  for (const auto& [key, value] : json.items()) {
    roots.push_back(key);
  }
  CHECK(roots == std::vector<std::string>({"version", "revision", "options"}));
  CHECK(json["revision"].is_null());
  std::string previous;
  bool sawUnsetKey = false;
  bool sawReleaseKey = false;
  bool sawGlobalShortcut = false;
  for (const auto& option : json["options"]) {
    const std::string path = option["path"];
    if (!(previous < path)) {
      umbriel::test::reportFailure(__FILE__, __LINE__, std::format("{} is out of order or repeated", path));
    }
    previous = path;
    for (const char* bound : {"min", "max"}) {
      if (option["type"] == "int" && option.contains(bound) && !option[bound].is_number_integer()) {
        umbriel::test::reportFailure(__FILE__, __LINE__, std::format("{} has a non-integer {}", path, bound));
      }
    }
    if (path == "input.touchpad.natural_scroll") {
      sawUnsetKey = true;
      CHECK(!option.contains("default"));
    }
    if (path == "keybinds.<name>.release") {
      sawReleaseKey = true;
      CHECK(option["type"] == "string");
      CHECK(option["format"] == "action");
      CHECK(!option.contains("default"));
    }
    if (path == "global_shortcuts.<name>.<name>") {
      sawGlobalShortcut = true;
      CHECK(option["type"] == "string");
      CHECK(option["format"] == "chord");
      CHECK(!option.contains("default"));
    }
  }
  CHECK(sawUnsetKey);
  CHECK(sawReleaseKey);
  CHECK(sawGlobalShortcut);
}

// Every value a key lists is one its reader accepts without complaint.
UMBRIEL_TEST(listedValuesAreAccepted) {
  const auto shaderPath = configPath().string() + ".glsl";
  {
    std::ofstream shader(shaderPath);
    shader << "vec4 animation(vec2 uv) { return umbriel_sample(uv); }";
  }
  int tried = 0;
  for (const KeyDescription& key : umbriel::registry::describeConfig(umbriel::Config{})) {
    for (const std::string_view value : key.values) {
      std::string concrete;
      // A string array lists the values its entries may take.
      const nlohmann::ordered_json setting =
          key.type == "string_array" ? nlohmann::ordered_json::array({value}) : nlohmann::ordered_json(value);
      toml::table document = documentSetting(key.path, setting, concrete);
      if (key.path == "animation.workspaces.style" && value == "reveal") {
        document.at_path("animation.workspaces").as_table()->insert("effect", "wipe");
        document.insert(
            "effects",
            toml::table{{"preset", toml::table{{"wipe", toml::table{{"kind", "animation"}, {"shader", shaderPath}}}}}}
        );
      }
      const Loaded loaded = load(document);
      ++tried;
      for (const std::string& message : loaded.messages) {
        if (message.contains(concrete)) {
          umbriel::test::reportFailure(
              __FILE__, __LINE__, std::format(R"({} = "{}" is listed but rejected: {})", key.path, value, message)
          );
        }
      }
    }
  }
  std::filesystem::remove(shaderPath);
  CHECK(tried > 50);
}

UMBRIEL_TEST(outputSdrTransferSchemaListsCanonicalValuesAndDefault) {
  const auto descriptions = umbriel::registry::describeConfig(umbriel::Config{});
  bool found = false;
  for (const auto& key : descriptions) {
    if (key.path == "output.<name>.sdr_transfer") {
      found = true;
      CHECK_EQ(key.type, std::string_view{"enum"});
      CHECK(key.values == std::vector<std::string_view>({"gamma22", "srgb"}));
      CHECK(key.defaultValue == "gamma22");
    }
  }
  CHECK(found);
}

UMBRIEL_TEST(outputColorProfileSchemaListsBuiltinSourcesAndDefault) {
  const auto descriptions = umbriel::registry::describeConfig(umbriel::Config{});
  bool found = false;
  for (const auto& key : descriptions) {
    if (key.path == "output.<name>.color_profile") {
      found = true;
      CHECK_EQ(key.type, std::string_view{"string"});
      CHECK(key.values == std::vector<std::string_view>({"none", "edid"}));
      CHECK(key.defaultValue == "none");
    }
  }
  CHECK(found);
}

UMBRIEL_TEST(outputSdrGamutSchemaListsCanonicalValuesAndDefault) {
  const auto descriptions = umbriel::registry::describeConfig(umbriel::Config{});
  bool found = false;
  for (const auto& key : descriptions) {
    if (key.path == "output.<name>.sdr_gamut") {
      found = true;
      CHECK_EQ(key.type, std::string_view{"enum"});
      CHECK(key.values == std::vector<std::string_view>({"srgb", "native"}));
      CHECK(key.defaultValue == "native");
    }
  }
  CHECK(found);
}

UMBRIEL_TEST(effectPoolSchemaReportsMembersPoliciesAndRequiredKind) {
  const auto descriptions = umbriel::registry::describeConfig(umbriel::Config{});
  bool kind = false;
  bool choose = false;
  bool selection = false;
  for (const auto& key : descriptions) {
    if (key.path == "effects.pool.<name>.kind") {
      kind = true;
      CHECK(key.values == std::vector<std::string_view>({"border", "window", "screen", "cursor"}));
      CHECK(key.defaultValue.is_null());
    } else if (key.path == "effects.pool.<name>.choose") {
      choose = true;
      CHECK_EQ(key.type, std::string_view("string_array"));
      CHECK(key.defaultValue.is_null());
    } else if (key.path == "effects.pool.<name>.selection") {
      selection = true;
      CHECK(key.values == std::vector<std::string_view>({"unused_first", "round_robin", "random"}));
      CHECK(key.defaultValue == "unused_first");
    }
  }
  CHECK(kind && choose && selection);
}

int main() {
  // The documents are partial configs; their unrelated complaints are filtered, not worth printing.
  setConsoleLogging(false);
  return RUN_TESTS();
}

UMBRIEL_TEST(nestedWindowBorderSettingsParseAndDescribeTheirPaths) {
  const auto dotted = load(
      toml::parse(
          "[[window_rule]]\nborder.style = \"chalk\"\nborder.placement = \"inset\"\n"
          "border.in_capture = true\nborder.chalk.cell_px = 2.0\n"
      )
  );
  CHECK(dotted.messages.empty());
  const auto& rule = dotted.config.windowRules.at(0);
  CHECK(rule.borderStyle == umbriel::BorderStyle::Chalk);
  CHECK(rule.borderPlacement == umbriel::BorderPlacement::Inset);
  CHECK(rule.borderInCapture.value_or(false));
  CHECK_EQ(rule.borderChalk.cellPx.value_or(0.0), 2.0);
  const auto nested = load(
      toml::parse(
          "[[window_rule]]\nborder = { style = \"chalk\", placement = \"inset\", "
          "in_capture = true, chalk = { cell_px = 2.0 } }\n"
      )
  );
  CHECK(nested.messages.empty());
  CHECK(nested.config.windowRules == dotted.config.windowRules);
  const auto schema = umbriel::registry::describeConfig(umbriel::Config{});
  for (const std::string_view key :
       {"window_rule[].border.style", "window_rule[].border.placement", "window_rule[].border.in_capture",
        "window_rule[].border.chalk.cell_px"}) {
    CHECK(std::ranges::any_of(schema, [&](const auto& field) { return field.path == key; }));
  }
}

UMBRIEL_TEST(nestedXwaylandSettingsParseAndDescribeTheirPaths) {
  const auto dotted = load(
      toml::parse(
          "[[window_rule]]\nmatch.is_xwayland = true\nxwayland.preserve_focus = true\nxwayland.restore_pointer = "
          "false\n"
      )
  );
  CHECK(dotted.messages.empty());
  const auto& rule = dotted.config.windowRules.at(0);
  CHECK(rule.matchXwayland.value_or(false));
  CHECK(rule.xwaylandPreserveFocus.value_or(false));
  CHECK(!rule.xwaylandRestorePointer.value_or(true));
  const auto nested = load(
      toml::parse(
          "[[window_rule]]\nmatch.is_xwayland = true\nxwayland = { preserve_focus = true, restore_pointer = false }\n"
      )
  );
  CHECK(nested.messages.empty());
  CHECK(nested.config.windowRules == dotted.config.windowRules);
  const auto changed = load(
      toml::parse(
          "[[window_rule]]\nmatch.is_xwayland = true\nxwayland.preserve_focus = false\nxwayland.restore_pointer = "
          "true\n"
      )
  );
  CHECK(changed.messages.empty());
  CHECK(changed.config.windowRules != dotted.config.windowRules);
  const auto schema = umbriel::registry::describeConfig(umbriel::Config{});
  for (const std::string_view key :
       {"window_rule[].xwayland.preserve_focus", "window_rule[].xwayland.restore_pointer"}) {
    CHECK(std::ranges::any_of(schema, [&](const auto& field) { return field.path == key; }));
  }
}

UMBRIEL_TEST(pointerConfinementBooleanParsesAndReloads) {
  const auto enabled = load(toml::parse("[[window_rule]]\nconfine_pointer = true\n"));
  CHECK(enabled.messages.empty());
  CHECK(enabled.config.windowRules.at(0).confinePointer.value_or(false));
  const auto disabled = load(toml::parse("[[window_rule]]\nconfine_pointer = false\n"));
  CHECK(disabled.messages.empty());
  CHECK(disabled.config.windowRules != enabled.config.windowRules);
  CHECK(disabled.config.windowRules.at(0).confinePointer.has_value());
  CHECK(!*disabled.config.windowRules.at(0).confinePointer);
  const auto invalid = load(toml::parse("[[window_rule]]\nconfine_pointer = \"yes\"\n"));
  CHECK(std::ranges::any_of(invalid.messages, [](const auto& message) { return message.contains("confine_pointer"); }));
}

UMBRIEL_TEST(shortcutsInhibitionRuleParsesAndParticipatesInReloads) {
  const auto enabled = load(toml::parse("[[window_rule]]\nallow_shortcuts_inhibit = true\n"));
  CHECK(enabled.messages.empty());
  CHECK(enabled.config.windowRules.at(0).allowShortcutsInhibit.value_or(false));
  const auto disabled = load(toml::parse("[[window_rule]]\nallow_shortcuts_inhibit = false\n"));
  CHECK(disabled.messages.empty());
  CHECK(disabled.config.windowRules != enabled.config.windowRules);
  CHECK(disabled.config.windowRules.at(0).allowShortcutsInhibit.has_value());
  CHECK(!disabled.config.windowRules.at(0).allowShortcutsInhibit.value_or(true));
  const auto omitted = load(toml::parse("[[window_rule]]\n"));
  CHECK(omitted.messages.empty());
  CHECK(!omitted.config.windowRules.at(0).allowShortcutsInhibit.has_value());
  const auto invalid = load(toml::parse("[[window_rule]]\nallow_shortcuts_inhibit = \"false\"\n"));
  CHECK(std::ranges::any_of(invalid.messages, [](const auto& message) {
    return message.contains("allow_shortcuts_inhibit") && message.contains("expected boolean");
  }));
  CHECK(std::ranges::none_of(invalid.messages, [](const auto& message) { return message.contains("unknown key"); }));
}

UMBRIEL_TEST(windowedFullscreenRuleIsOptionalAndStrictlyBoolean) {
  const auto enabled = load(toml::parse("[[window_rule]]\nwindowed_fullscreen = true\n"));
  CHECK(enabled.messages.empty());
  CHECK(enabled.config.windowRules.at(0).windowedFullscreen.value_or(false));
  const auto disabled = load(toml::parse("[[window_rule]]\nwindowed_fullscreen = false\n"));
  CHECK(disabled.messages.empty());
  CHECK(disabled.config.windowRules != enabled.config.windowRules);
  CHECK(disabled.config.windowRules.at(0).windowedFullscreen.has_value());
  CHECK(!*disabled.config.windowRules.at(0).windowedFullscreen);
  const auto omitted = load(toml::parse("[[window_rule]]\n"));
  CHECK(omitted.messages.empty());
  CHECK(!omitted.config.windowRules.at(0).windowedFullscreen.has_value());
  for (const char* value : {"\"false\"", "1", "1.0", "[]", "{}"}) {
    const auto invalid = load(toml::parse(std::format("[[window_rule]]\nwindowed_fullscreen = {}\n", value)));
    CHECK(!invalid.config.windowRules.at(0).windowedFullscreen.has_value());
    CHECK(std::ranges::any_of(invalid.messages, [](const auto& message) {
      return message.contains("windowed_fullscreen") && message.contains("expected boolean");
    }));
    CHECK(std::ranges::none_of(invalid.messages, [](const auto& message) { return message.contains("unknown key"); }));
  }
}

UMBRIEL_TEST(mouseSensitivityRulesParseAndParticipateInReloads) {
  const auto configured = load(
      toml::parse("[[window_rule]]\nmouse.sensitivity_multiplier = 0.8\nmouse.raw_sensitivity_multiplier = 0.5\n")
  );
  CHECK(configured.messages.empty());
  CHECK_EQ(configured.config.windowRules.at(0).mouse.defaults.sensitivityMultiplier.value_or(1.0), 0.8);
  CHECK_EQ(configured.config.windowRules.at(0).mouse.defaults.rawSensitivityMultiplier.value_or(1.0), 0.5);
  for (const std::string definition : {
           "mouse = { sensitivity_multiplier = 0.8, raw_sensitivity_multiplier = 0.5 }\n",
           "[window_rule.mouse]\nsensitivity_multiplier = 0.8\nraw_sensitivity_multiplier = 0.5\n",
       }) {
    const auto nested = load(toml::parse("[[window_rule]]\n" + definition));
    CHECK(nested.messages.empty());
    CHECK(nested.config.windowRules == configured.config.windowRules);
  }
  const auto schema = umbriel::registry::describeConfig(umbriel::Config{});
  for (const std::string_view key :
       {"window_rule[].mouse.sensitivity_multiplier", "window_rule[].mouse.raw_sensitivity_multiplier",
        "window_rule[].mouse.sensitivity_warning", "window_rule[].mouse.wheel_multiplier"}) {
    CHECK(std::ranges::any_of(schema, [&](const auto& field) { return field.path == key; }));
  }
  for (const std::string key :
       {"mouse.sensitivity_multiplier", "mouse.raw_sensitivity_multiplier", "mouse.wheel_multiplier"}) {
    const auto omitted = load(toml::parse("[[window_rule]]\n"));
    const auto explicitDefault = load(toml::parse("[[window_rule]]\n" + key + " = 1\n"));
    CHECK(explicitDefault.messages.empty());
    CHECK(omitted.config.windowRules != explicitDefault.config.windowRules);
    for (const std::string value : {"0", "-1", "0.001", "10.01", "100", "1e308"}) {
      const auto valid = load(toml::parse("[[window_rule]]\n" + key + " = " + value + "\n"));
      CHECK(valid.messages.empty());
      const auto& rule = valid.config.windowRules.at(0);
      const auto factor = key == "mouse.sensitivity_multiplier" ? rule.mouse.defaults.sensitivityMultiplier
          : key == "mouse.raw_sensitivity_multiplier"           ? rule.mouse.defaults.rawSensitivityMultiplier
                                                                : rule.mouse.defaults.wheelMultiplier;
      CHECK_EQ(factor.value_or(1.0), std::stod(value));
    }
    for (const std::string value : {"inf", "-inf", "nan", "\"fast\""}) {
      const auto invalid = load(toml::parse("[[window_rule]]\n" + key + " = " + value + "\n"));
      CHECK(std::ranges::any_of(invalid.messages, [&](const auto& message) { return message.contains(key); }));
      CHECK(!invalid.config.windowRules.at(0).mouse.defaults.sensitivityMultiplier.has_value());
      CHECK(!invalid.config.windowRules.at(0).mouse.defaults.rawSensitivityMultiplier.has_value());
      CHECK(!invalid.config.windowRules.at(0).mouse.defaults.wheelMultiplier.has_value());
    }
  }
}

UMBRIEL_TEST(mouseSensitivityWarningCanBeDisabledAndReloaded) {
  const auto omitted = load(toml::parse("[[window_rule]]\n"));
  CHECK(omitted.config.windowRules.at(0).mouse.defaults.sensitivityWarning.value_or(true));
  const auto disabled = load(toml::parse("[[window_rule]]\nmouse.sensitivity_warning = false\n"));
  CHECK(disabled.messages.empty());
  CHECK(!disabled.config.windowRules.at(0).mouse.defaults.sensitivityWarning.value_or(true));
  CHECK(omitted.config.windowRules != disabled.config.windowRules);
  const auto enabled = load(toml::parse("[[window_rule]]\nmouse.sensitivity_warning = true\n"));
  CHECK(enabled.messages.empty());
  CHECK(enabled.config.windowRules.at(0).mouse.defaults.sensitivityWarning.value_or(false));
  CHECK(enabled.config.windowRules != disabled.config.windowRules);
}

UMBRIEL_TEST(mouseDeviceArraysAndNestedTablesConfigureTheSameWindowRule) {
  const auto inlineRules = load(
      toml::parse(
          "[[window_rule]]\nmouse.raw_sensitivity_multiplier = 1.0\nmouse.wheel_multiplier = 0.5\n"
          "mouse.device = [\n"
          "{ name = \"First Mouse\", raw_sensitivity_multiplier = 0.01, sensitivity_warning = false },\n"
          "{ name = \"Second Mouse\", raw_sensitivity_multiplier = 0.05, wheel_multiplier = 2.0 }\n]\n"
      )
  );
  CHECK(inlineRules.messages.empty());
  const auto tables = load(
      toml::parse(
          "[[window_rule]]\nmouse.raw_sensitivity_multiplier = 1.0\nmouse.wheel_multiplier = 0.5\n"
          "[[window_rule.mouse.device]]\nname = \"First Mouse\"\nraw_sensitivity_multiplier = 0.01\n"
          "sensitivity_warning = false\n"
          "[[window_rule.mouse.device]]\nname = \"Second Mouse\"\nraw_sensitivity_multiplier = 0.05\nwheel_multiplier "
          "= 2.0\n"
      )
  );
  CHECK(tables.messages.empty());
  CHECK(inlineRules.config.windowRules == tables.config.windowRules);
  const auto& mouse = inlineRules.config.windowRules.at(0).mouse;
  CHECK_EQ(mouse.devices.size(), size_t{2});
  CHECK_EQ(mouse.forDevice("First Mouse").rawSensitivityMultiplier.value_or(1.0), 0.01);
  CHECK_EQ(mouse.forDevice("First Mouse").wheelMultiplier.value_or(1.0), 0.5);
  CHECK(!mouse.forDevice("First Mouse").sensitivityWarning.value_or(true));
  CHECK_EQ(mouse.forDevice("Second Mouse").wheelMultiplier.value_or(1.0), 2.0);
  CHECK_EQ(mouse.forDevice("Other Mouse").rawSensitivityMultiplier.value_or(0.0), 1.0);
  const auto schema = umbriel::registry::describeConfig(umbriel::Config{});
  for (const std::string_view key :
       {"window_rule[].mouse.device[].name", "window_rule[].mouse.device[].sensitivity_multiplier",
        "window_rule[].mouse.device[].raw_sensitivity_multiplier", "window_rule[].mouse.device[].wheel_multiplier",
        "window_rule[].mouse.device[].sensitivity_warning"}) {
    CHECK(std::ranges::any_of(schema, [&](const auto& field) { return field.path == key; }));
  }
}

UMBRIEL_TEST(mouseDeviceOverridesRequireUniqueNonemptyNamesWithinEachWindowRule) {
  const auto loaded = load(
      toml::parse(
          "[[window_rule]]\nmouse.device = ["
          "{ name = \"First Mouse\", wheel_multiplier = 0.5 },"
          "{ name = \"First Mouse\", wheel_multiplier = 2.0 },"
          "{ name = \"\", wheel_multiplier = 2.0 },"
          "{ raw_sensitivity_multiplier = 0.1 } ]\n"
      )
  );
  CHECK(!loaded.messages.empty());
  CHECK_EQ(loaded.config.windowRules.at(0).mouse.devices.size(), size_t{1});
  CHECK_EQ(loaded.config.windowRules.at(0).mouse.forDevice("First Mouse").wheelMultiplier.value_or(1.0), 0.5);
}

UMBRIEL_TEST(mouseActivityNestedTablesResolveIndependentStateOverrides) {
  const auto loaded = load(toml::parse(R"(
[input.mouse.activity.sleep]
enabled = false
threshold_px = 5.0
window_ms = 250
[input.mouse.activity.wake]
enabled = true
threshold_px = 12.0
window_ms = 300
[[input.device]]
name = "Gaming Mouse"
[input.device.activity.sleep]
threshold_px = 8.0
[input.device.activity.wake]
enabled = false
window_ms = 400
)"));
  CHECK(loaded.messages.empty());
  const auto& input = loaded.config.input;
  const auto* device = input.findDevice("Gaming Mouse");
  CHECK(device != nullptr);
  if (device != nullptr) {
    const auto sleep = device->activity.sleep.resolve(input.mouse.activity.sleep);
    CHECK(!sleep.enabled);
    CHECK_EQ(sleep.thresholdPx, 8.0);
    CHECK_EQ(sleep.windowMs, 250);
    const auto wake = device->activity.wake.resolve(input.mouse.activity.wake);
    CHECK(!wake.enabled);
    CHECK_EQ(wake.thresholdPx, 12.0);
    CHECK_EQ(wake.windowMs, 400);
  }
  const auto schema = umbriel::registry::describeConfig(umbriel::Config{});
  for (const std::string prefix : {"input.mouse.activity.", "input.device[].activity."}) {
    for (const std::string state : {"sleep.", "wake."}) {
      for (const std::string key : {"enabled", "threshold_px", "window_ms"}) {
        CHECK(std::ranges::any_of(schema, [&](const auto& field) { return field.path == prefix + state + key; }));
      }
    }
  }
}

UMBRIEL_TEST(mouseActivityInvalidValuesUseNormalConfigValidation) {
  const auto loaded = load(toml::parse(R"(
[input.mouse.activity.sleep]
enabled = "yes"
threshold_px = nan
window_ms = 0
[input.mouse.activity.wake]
threshold_px = -1.0
window_ms = 10001
[[input.device]]
name = "Gaming Mouse"
[input.device.activity.wake]
threshold_px = "small"
window_ms = "quick"
)"));
  CHECK(!loaded.messages.empty());
  CHECK(loaded.config.input.mouse.activity.sleep.enabled);
  CHECK_EQ(loaded.config.input.mouse.activity.sleep.thresholdPx, 0.0);
  CHECK_EQ(loaded.config.input.mouse.activity.sleep.windowMs, 1);
  CHECK_EQ(loaded.config.input.mouse.activity.wake.thresholdPx, 0.0);
  CHECK_EQ(loaded.config.input.mouse.activity.wake.windowMs, 10000);
  const auto& override = loaded.config.input.devices.at(0).activity.wake;
  CHECK(!override.thresholdPx.has_value());
  CHECK(!override.windowMs.has_value());
}
