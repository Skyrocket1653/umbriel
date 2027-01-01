# Appearance

Configure Umbriel's colors, borders, blur, and shadows. Title bars have their own page, [Title bars](title-bars.md); the tab group bar is under [Tab bar](tab-groups.md#tab-bar); per-application overrides are [Appearance rules](window-rules-appearance.md).

```toml
# Thicker borders and rounder corners
[appearance]
border_width = 3
corner_radius = 14
```

## Colors

```toml
[colors]
background = "#000000FF"
text_primary = "#B5B5B5FF"
text_muted = "#939393FF"
accent_primary = "#B5B5B5FF"
accent_secondary = "#939393FF"
warning = "#BDA86BFF"
error = "#C47A76FF"
insert_hint = "#B5B5B580"
backdrop = "#111111FF"
shadow = "#0000007F"
```

Colors use `#RRGGBB` or `#RRGGBBAA`.

| Key                | Description                                                             |
| ------------------ | ----------------------------------------------------------------------- |
| `background`       | Background for Umbriel panels and banners.                              |
| `text_primary`     | Primary text.                                                           |
| `text_muted`       | Secondary help and status text.                                         |
| `accent_primary`   | Titles, key chords, and primary emphasis.                               |
| `accent_secondary` | Secondary emphasis and group headings.                                  |
| `warning`          | Warning text and borders.                                               |
| `error`            | Error text and confirmation borders.                                    |
| `insert_hint`      | Drop-target preview during dragging.                                    |
| `backdrop`         | Fullscreen background and RGB color of the opaque emergency lock blank. |
| `shadow`           | Window shadow color.                                                    |

### Border colors

```toml
[colors.border]
focused = "#000000FF"
unfocused = "#000000FF"
outer = "#000000FF"
chalk_focused = "#B5B5B5FF"
chalk_unfocused = "#555555FF"
floating_chalk_focused = "#AA92B5FF"
floating_chalk_unfocused = "#66586EFF"
cast_chalk_unfocused = "#807342FF"
```

`focused` and `unfocused` color the inner border; `outer` colors the optional outer border. A [window rule](window-rules-appearance.md#borders-that-show-window-state) can override any of them for the windows it matches. The chalk fallback palette uses gray for tiled windows and muted purple for floating windows. For recorded windows it alternates these colors with warning yellow (or `cast_chalk_unfocused` for inactive windows), in three pairs. Explicit chalk foreground lists override these defaults.

### Overview colors

```toml
[colors.overview]
background_tint = "#00000000"
workspace_background = "#000000FF"
badge = "#B5B5B5FF"
# Optional caption colors; omit to inherit colors.background/text_primary/text_muted.
# caption_background = "#000000FF"
# caption_text = "#B5B5B5FF"
# caption_muted = "#939393FF"
fullscreen_border = "#B5B5B5FF"
fullscreen_border_unfocused = "#555555FF"
maximized_edges_border = "#B5B5B5FF"
maximized_edges_border_unfocused = "#555555FF"
```

| Key                    | Description                                |
| ---------------------- | ------------------------------------------ |
| `background_tint`      | Tint over the desktop behind the overview. |
| `workspace_background` | Base color of workspace bands and focused desktop beneath wallpaper. |
| `badge`                | Shortcut badge color.                      |
| `caption_background`, `caption_text`, `caption_muted` | Optional caption-specific colors; inherit the main theme if omitted. |
| `fullscreen_border`, `fullscreen_border_unfocused` | Focused and unfocused solid fullscreen preview frame. |
| `maximized_edges_border`, `maximized_edges_border_unfocused` | Focused and unfocused solid maximized-to-edges preview frames. Chalk frames use the normal window-rule palette, optionally overridden by `[overview.maximized_edges_border_chalk]`. |

See [Workspace overview](workspaces-overview.md#settings-and-behavior) and [Spread overview](spread-overview.md) for overview behavior.

## Windows

```toml
[appearance]
prefer_no_csd = true
border_width = 2
outer_border_width = 0
corner_radius = 10
corner_clip = "content"
drag_opacity = 0.75
opaque_fullscreen = true
```

| Key                  | Default | Description                                                                                         |
| -------------------- | ------- | --------------------------------------------------------------------------------------------------- |
| `prefer_no_csd`      | `true`  | Ask applications to leave decorations to Umbriel. The [title bar](title-bars.md) is set separately. |
| `border_width`       | `2`     | Inner border width in logical pixels.                                                               |
| `outer_border_width` | `0`     | Outer ring width in logical pixels.                                                                 |
| `corner_radius`      | `10`    | Radius of the whole decorated window; `0` keeps it square.                                          |
| `corner_clip`        | `"content"` | `"content"` rounds the client surface; `"border"` rounds the outside frame around square content. |
| `drag_opacity`       | `0.75`  | Opacity while dragging a window.                                                                    |
| `opaque_fullscreen`  | `true`  | Draw fullscreen windows over the backdrop and ignore window rule `opacity`.                         |

- Borders draw outside the window content and count in layout spacing.
- With `corner_clip = "border"`, the configured widths are minimum thicknesses, including at the diagonal corner.
  The straight sides grow as necessary: for a single band with radius `r` and minimum width `m`, the smallest
  whole-pixel thickness is `max(m, ceil(r - (r - m) / sqrt(2)))` when `r > m`. For example, radius 14 and
  minimum width 2 yield straight sides 6 logical pixels wide; minimum width 4 yields 7. If both border bands
  are present, the outer band keeps its nominal width and the inner band grows around the square client.
  A zero total border width still makes a borderless window. Tiling reserves the widened global frame width;
  per-window overrides retain the normal rule behavior of not changing global tile spacing.
- The setting does not force borders onto real fullscreen or maximized-to-edges windows. Explicit inset borders
  (including casting indicators) are still drawn over the content at their requested width.
- A [window rule](window-rules-appearance.md#borders-corners-and-shadow) can override the border widths and corner radius for matching windows.
- With `opaque_fullscreen = false`, a translucent fullscreen window shows the desktop behind it and can be blurred.

> [!NOTE]
> Restart applications after changing `prefer_no_csd`; they read it when they connect.

## Blur

```toml
[appearance.blur]
enabled = true
client_requests = true
optimized = true
passes = 2
radius = 5
noise = 0.02
brightness = 0.9
contrast = 0.9
saturation = 1.1
```

| Key               | Default | Description                                                              |
| ----------------- | ------- | ------------------------------------------------------------------------ |
| `enabled`         | `true`  | Enable blur rendering.                                                   |
| `client_requests` | `true`  | Default for honoring client blur requests; window rules can override it. |
| `optimized`       | `true`  | Share one cached background blur across surfaces on an output.           |
| `passes`          | `2`     | Blur passes from 0 to 8.                                                 |
| `radius`          | `5`     | Blur radius from 0 to 100.                                               |
| `noise`           | `0.02`  | Noise overlay from 0.0 to 1.0.                                           |
| `brightness`      | `0.9`   | Brightness multiplier from 0.0 to 2.0.                                   |
| `contrast`        | `0.9`   | Contrast multiplier from 0.0 to 2.0.                                     |
| `saturation`      | `1.1`   | Saturation multiplier from 0.0 to 2.0.                                   |

- `enabled` is the master switch. Each window or panel still opts in through a [window rule](window-rules-appearance.md) or [layer rule](layer-rules.md), and blur shows only where it is transparent.
- Applications can also ask for blur themselves through `ext_background_effect_v1`: the application decides which part of its surface is blurred, even without a rule, and can turn blur off even under a rule. Set `client_requests = false` to ignore these requests by default, or use a window rule's [`blur_client_requests`](window-rules-appearance.md#client-blur-requests) for individual windows and their popups. `enabled = false` disables all blur, including requests allowed by a rule.
- Optimized blur samples the wallpaper. Set `optimized = false` to blur the live windows behind a surface, at a higher rendering cost.
- Apps that clear their content before closing can leave a blurred rectangle; see [Transparent content and blur](window-rules-appearance.md#transparent-content-and-blur).

### GTK 4 applications

Some GTK 4 applications create a background-effect object even when their content does not request blur. Its empty blur region asks Umbriel to leave the background unblurred, including when a matching window rule sets `blur = true`.

To let Umbriel's rules control blur for one application and its popups, set `blur_client_requests = false` on a matching rule:

```toml
[[window_rule]]
match.app_id = '^org\.gnome\.Nautilus$'
blur = true
blur_client_requests = false
```

The rule takes effect on config reload, including for open windows. The window still needs transparency for the blur to show.

To ignore client requests by default for all applications:

```toml
[appearance.blur]
enabled = true
client_requests = false
```

Keep `blur = true` on matching window rules. Applications that need to request their own blur can opt back in with `blur_client_requests = true`, even under this disabled default.

To prevent a GTK application from using the protocol at all, launch it with GTK's [`GDK_WAYLAND_DISABLE`](https://docs.gtk.org/gtk4/running.html#GDK_WAYLAND_DISABLE) environment variable, replacing `your-app` with its command:

```sh
GDK_WAYLAND_DISABLE=ext_background_effect_manager_v1 your-app
```

Fully quit the application before relaunching it so the new process reads the variable. The environment variable is an alternative to ignoring client requests through Umbriel's configuration; it is not needed with `blur_client_requests = false`.

## Shadow

```toml
[appearance.shadow]
enabled = true
softness = 10
offset_x = 2
offset_y = 2
```

| Key        | Default | Description                                     |
| ---------- | ------- | ----------------------------------------------- |
| `enabled`  | `true`  | Draw shadows behind tiled and floating windows. |
| `softness` | `10`    | Blur softness from 0 to 200.                    |
| `offset_x` | `2`     | Horizontal offset from -200 to 200.             |
| `offset_y` | `2`     | Vertical offset from -200 to 200.               |

- A window's shadow falls on overlapping floating, pinned, and scratchpad windows below it. Tiled windows never shadow each other.
- Fullscreen windows have no shadow.
- A [window rule](window-rules-appearance.md#borders-corners-and-shadow) can turn the shadow on or off for matching windows.

## Native chalk borders

Set `border.style = "chalk"` in a window rule to fill the native border with an animated speckle pattern. The global default is `style = "chalk"` in `[appearance.border]`; window rules can override it with `solid` or `off`. Fullscreen uses a square exterior ring only, with no layout inset, and overview inherits the window style unless overridden. The empty hole of the exterior ring does not prevent direct scanout. Set `border.placement = "inset"` to draw inside the window, including fullscreen windows, without reserving space. Inset borders use the rule's `border_width`. The default placement is `"outside"`.

```toml
[appearance.border.chalk]
pixel_seconds_per_update = 8.0
segment_seconds_per_update = 8.0
fade_seconds = 2.0
fade_fps = 12
boundary_jump_fraction = 0.4
cell_px = 1.0
always_flip_spacing = 8
pattern_sets = 4
patterns_per_set = 4
palette_repeats = 1.0
randomize_initial_pattern = true
background = "#000000FF"
foreground = ["#B5B5B5FF"]

[[window_rule]]
match.is_fullscreen = true
match.is_cast_target = true
border.style = "chalk"
border.placement = "outside"
border_width = 4
border.chalk = { randomize_initial_pattern = false, background = "#00000000", foreground = ["#BDA86BFF"] }

[appearance.screen.inner_border]
in_capture = false
when_not_casting = { style = "off" }

[appearance.screen.inner_border.when_casting]
style = "chalk"
width = 4
chalk = { randomize_initial_pattern = false, background = "#00000000", foreground = ["#BDA86BFF"] }
unfocused_chalk = { foreground = ["#807342FF"] }
```

Inset borders can appear in individual window captures. Set `in_capture = true` in `[appearance.border]` to enable this by default, or set `border.in_capture = true` or `false` on a matching window rule. This defaults to false. It applies to solid and chalk insets, including fullscreen insets, and is independent of the output-wide border's capture setting.

Each `border.chalk`, `chalk`, or `unfocused_chalk` table can override the shared chalk values. Output states accept `off`, `solid`, and `chalk`; use `color` for a solid output border. `in_capture` controls whether the output border appears in the capture. An alpha of `00` leaves the scene visible through that palette entry.

`pixel_seconds_per_update` controls when dots switch on or off. `segment_seconds_per_update` controls when palette segments change. Both are measured to the nearest millisecond. The shared `seconds_per_update` setting supplies the default for either interval that is omitted. Coincident updates share one fade. When the intervals differ, each boundary advances its own component. A fade ends by the next scheduled boundary.

The renderer pre-generates the configured mask rows at startup and shares them across borders. A config reload resizes the cache when the number of rows changes. `pattern_sets` selects how many sets to cycle through (1–16, default 4). `patterns_per_set` selects how many patterns each set contains (even integers from 2 to 16, default 4). The second half of each set inverts the first half. At a fixed border geometry, every cell is foreground for half the pattern steps in a complete set. Each edge includes the corner at its clockwise end.

Chalk fits the shared pattern to the border at draw time and requests additional frames during fades. Use `fade_seconds = 0` for instant changes. The fade is capped to the update interval. Setting `always_flip_spacing = 0` disables the forced flip dots. `cell_px` is measured in buffer pixels.
