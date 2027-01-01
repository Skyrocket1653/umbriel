# Workspace Overview

The workspace overview displays every workspace and lets you navigate, focus, close, and move windows. To pick any window from one flat grid instead, use the [spread overview](spread-overview.md). Workspace backgrounds span the output perpendicular to the workspace axis, while window previews retain their zoom and spacing. Wallpaper repeats across each band at the preview zoom, without stretching or rescaling; the spread retains its rounded inset.

![The workspace overview showing the windows of each workspace](assets/workspaces-overview.webp)

Opening overview preserves the selected window's activation, focused appearance and `match.is_focused` rules. Selecting another window transfers that state, including when the shell holds an overview keyboard-capture layer. Keyboard input stays with overview or its shell UI until overview closes; the selected application does not receive it.

## Settings and behavior

```toml
[overview]
zoom = 0.5
scroll_factor_horizontal = 1.0
scroll_factor_vertical = 1.0
background_blur = true
workspace_wallpaper = true
shortcuts = true
titles = true
close_buttons = false
caption_show_title = true
caption_show_app_id = true
caption_show_state = true
caption_show_labels = true
caption_font = ""
caption_padding = 8
caption_wrap = true
caption_opacity = 1.0
caption_blur = true
caption_blur_strength = 1.0
shortcut_keys = "1234567890"
right_button_pan = true
fullscreen_focus_border = true
maximized_edges_focus_border = true
# fullscreen_border_style = "chalk" # Optional; inherits window border style.
# maximized_edges_border_style = "chalk" # Optional; inherits window border style.

[overview.navigation_controls]
enabled = true
anchor = "bottom_right"
layout = "grid"
grid_order = ["up", "right", "down", "left"]
window_grid_order = ["up", "right", "down", "left"]
management_enabled = true
create_and_move = false
group_order = ["navigate_window", "move_window", "window_size", "window_layout", "window_close", "navigate_workspace", "reorder_workspace", "create_workspace", "create_and_move", "workspace_manage"]
window_size_order = ["cycle_width", "maximize", "fullscreen", "cycle_height", "maximize_to_edges"]
window_layout_order = ["toggle_floating", "next_tab", "toggle_tabbed", "focus_floating", "previous_tab"]
window_close_order = ["close", "force_kill"]
workspace_manage_order = ["toggle_layout", "delete_workspace"]
confirm_kill = true
workspace_navigation_order = ["up", "down"]
reorder_order = ["up", "down"]
create_order = ["up", "down"]
create_and_move_order = ["up", "down"]
group_gap = 12
section_gap = 20
opacity = 1.0
blur = false
blur_strength = 1.0
button_size = 48
gap = 4
margin = 16
# x = 0 # Used with anchor = "custom"
# y = 0
```

| Key                        | Default        | Description                                                  |
| -------------------------- | -------------- | ------------------------------------------------------------ |
| `zoom`                     | `0.5`          | Workspace preview scale from 0.1 to 0.75.                    |
| `scroll_factor_horizontal` | `1.0`          | Horizontal gesture and wheel sensitivity.                    |
| `scroll_factor_vertical`   | `1.0`          | Vertical gesture and wheel sensitivity.                      |
| `background_blur`          | `true`         | Blur the desktop behind the overview.                        |
| `workspace_wallpaper`      | `true`         | Show each output's background inside its workspace previews. |
| `shortcuts`                | `true`         | Show and accept keyboard shortcut badges.                    |
| `titles`                   | `true`         | Show each window's title along the bottom of its card.       |
| `close_buttons`            | `false`         | Show a close button on each card.                            |
| `shortcut_keys`            | `"1234567890"` | Preferred keys for shortcut badges.                          |
| `right_button_pan`         | `true`        | Also navigate the overview with a right-button drag.         |
| `fullscreen_focus_border`  | `true`         | Draw an overview-only frame around fullscreen previews. |
| `maximized_edges_focus_border` | `true` | Draw an overview-only frame around maximized-to-edges previews. |
| `fullscreen_border_style` | inherited | Fullscreen preview frame style: `solid`, `chalk` or `off`; omit to inherit. |
| `maximized_edges_border_style` | inherited | Maximized-to-edges preview frame style: `solid`, `chalk` or `off`; omit to inherit. |
| `caption_show_title`, `caption_show_app_id`, `caption_show_state` | `true` | Independently show the title, app ID and window state. Layout membership and presentation are combined, for example Tabbed / Maximized to edges. |
| `caption_show_screencast` | `true` | Show a yellow Screencast: Active indicator on captured windows only. |
| `caption_show_labels` | `true` | Show the Title, App ID, State and Screencast labels. |
| `caption_font` | `""` | Pango font description; empty inherits the title-bar font. |
| `caption_padding` | `8` | Horizontal padding in logical pixels; vertical padding is half. |
| `caption_wrap` | `true` | Wrap the title and metadata onto multiple lines when there is enough height; otherwise use one ellipsized line. |
| `caption_opacity` | `1.0` | Opacity of the caption background, not its text. |
| `caption_blur` | `true` | Blur behind captions using the global appearance blur, if enabled. |
| `caption_blur_strength` | `1.0` | Strength of the caption blur, from 0 to 1. |

Background blur uses `[appearance.blur]`. Workspace previews cast a shadow according to `[appearance.shadow]`. `colors.overview.workspace_background` is the shared base color of the focused desktop and its overview band, opaque black by default. Wallpapers draw over that color, and output-sized wallpapers repeat across the overview band without changing their preview zoom. With background blur disabled, `colors.backdrop` appears between the bands instead of the real desktop wallpaper. Set `workspace_wallpaper = false` for solid-color overview bands, and use `colors.overview.background_tint = "#00000000"` for an untinted backdrop. Explicit background blur retains its wallpaper source.

Every key except `zoom`, the two scroll factors, `right_button_pan`, the two edge-preview settings and `navigation_controls` also applies to the [spread overview](spread-overview.md#settings), which has its own `[overview.spread]` table.

### Navigation controls

The controls are enabled by default on each output in the workspace overview only.
Set `enabled = false` to hide the entire grid, or `management_enabled = false` to retain only the four focus
buttons. A click focuses a neighboring window, keeping the overview open. At the end of the layout, a direction along
the workspace axis selects the next or previous workspace, retaining its last focused window. Other edge clicks do
nothing. Clicking and releasing on different buttons cancels the action; the control does not receive card drags.

The controls form a two-row grid of groups, in this default order:

| Group | Buttons | Behavior |
| --- | --- | --- |
| `navigate_window` | Up, right / down, left | Focus neighboring windows or workspaces. |
| `move_window` | Up, right / down, left | Move the focused window vertically (or to an adjacent workspace); horizontally consume into or expel from a column. |
| `window_size` | Cycle primary extent, maximize, fullscreen / cycle secondary extent, maximize to edges | Resize or toggle the focused window. |
| `window_layout` | Toggle floating, toggle tabbed, previous/next tab, focus opposite floating state | Change window or column layout and focus. |
| `window_close` | Close / force kill | Request a normal close or forcefully terminate the client. |
| `navigate_workspace` | Up / down | Select the previous or next workspace directly. |
| `reorder_workspace` | Up / down | Move the active workspace up or down. |
| `create_workspace` | Up / down | Insert and focus an empty workspace above or below the active one. |
| `create_and_move` | Up / down | Insert a new workspace and move the focused window into it, atomically. Optional; enable with `create_and_move = true`. |
| `workspace_manage` | Toggle layout / delete workspace | Cycle workspace layout or delete an eligible empty workspace. |

A titlebar in the move-window icon identifies a window, while a plain rectangle identifies a workspace. A dashed
rectangle and plus represent a workspace being created; the optional combined icon contains a titlebar window in
the new workspace. Management buttons dispatch the existing compositor actions, so their restrictions remain
unchanged (for example, workspace creation requires a dynamic output).

`group_order` lists unique groups from left to right. Omit a group to hide it, or use an empty array
to hide all groups. Existing six-group lists remain valid and continue displaying only those groups.
The four new `*_order` arrays shown above reorder or hide individual actions within their groups
in row-major order. Omit an action to hide it; an empty array hides the group. Unknown, duplicated,
or out-of-group action names are rejected.

Force kill uses the configured error color and a distinct lightning icon, rather than the normal close X.
By default, the first click arms the focused window; a second click on the same control and target within
1.5 seconds confirms the kill. The armed icon uses the warning color. Moving away or clicking another
control cancels it. Set `confirm_kill = false` for direct activation. Force kill can terminate other windows
of the same client and lose unsaved work. Workspace deletion retains the existing empty, anonymous
workspace and minimum-count safeguards.
`grid_order` and `window_grid_order` independently arrange the four directions in row-major order:
top-left, top-right, bottom-left, bottom-right. Each must contain up, right, down and left exactly once.
`workspace_navigation_order`, `reorder_order`, `create_order` and `create_and_move_order` independently arrange each two-button group
top to bottom, with up and down exactly once. Invalid orders are ignored with a configuration warning.
The previous D-pad layout is no longer displayed; legacy `layout = "dpad"` is accepted as an alias for grid.

`anchor` accepts `top_left`, `top`, `top_right`, `left`, `center`, `right`, `bottom_left`, `bottom`,
`bottom_right` or `custom`. Custom `x` and `y` specify the upper-left corner of the entire grid in logical pixels
relative to the output's usable area, clamped within it. `button_size`, `gap` (within groups),
`group_gap` (between groups of the same category), `section_gap` (between window and workspace categories) and
`margin` are logical pixels. Both group and section spacing follow the configured group order. On outputs too narrow for the entire grid, the
optional combined group is dropped first, then the additional management groups, then the original management groups; basic navigation remains wherever it fits.

The controls stay visible while right- or middle-button panning; clicks cannot activate them until the pan is released. The default button size is 48 logical pixels.

The controls use existing title-bar background and primary text colors, with configured error/warning accents for close/kill. The default opacity is 100% (fully opaque once the overview animation settles).
`opacity` sets the overall opacity of the buttons (0 to 1; zero also disables their input).
Set `blur = true` to blur the content directly behind the rounded buttons independently of desktop/window
blur; `blur_strength` (0 to 1) controls the strength. The blur uses the radius, passes and other tuning from
`[appearance.blur]`. Lower the opacity if you want to see the blurred backdrop through the buttons.

Fullscreen cards can round while entering the workspace overview, returning to square
on exit. They obey `appearance.corner_clip`. The `content` mode clips only the mirror, while `border`
leaves the entire client rectangular and rounds an exterior ring. In border mode unfocused fullscreen previews also
get their unfocused frame when space permits. Solid frames use the corresponding colors from `[colors.overview]`.
Both edge preview styles inherit the resolved window border style, chalk by default. Chalk frames use the existing global and matching window-rule chalk settings, including floating and recording colors. An existing inset chalk frame fades into the exterior ring instead of doubling it. Fullscreen recording indicators are yellow exterior frames by default, not insets; the caption also shows Screencast: Active.
To override those settings specifically for previews, use `[overview.fullscreen_border_chalk]` or
`[overview.maximized_edges_border_chalk]` (the same keys as `[appearance.border.chalk]`).
Actual fullscreen and maximized-to-edges geometry is unchanged. The configured minimum frame width is scaled with the zoom;
if the inter-workspace gap is too small, the preview radius is reduced, and the ring width is capped by the available
padding. The projected outer edges of a single-tile scrolling column determine its preview's extent along the
strip, including fullscreen columns. The cross-axis frame may use workspace band padding, so it does not force
unnecessary shrinking along the scrolling axis. Stacked columns and other layouts retain a conservative fit on
both axes. Mirrors preserve their aspect ratio without cropping or reconfiguring client content. Both sides of the
workspace band gain padding along the workspace axis using the scaled layout gap and
effective global border width, capped at one quarter of the inter-workspace gap per side. Wallpaper retains its
original preview scale and the extra padding is filled by the workspace background. Set
both `fullscreen_focus_border = false` and `maximized_edges_focus_border = false` for unextended bands. Neither ring uses a separate dashed or segmented outline. Previous/next tab controls are stacked in one column by default (next above previous), using `column-focus-tab-previous` and `column-focus-tab-next`, honoring the existing tab wrap setting. If you have overridden `window_layout_order`, include `previous_tab` and `next_tab` to show these buttons.

### Open and navigate

Press `Mod+O` by default, or use an [overview action](actions.md#overview). Opening the overview temporarily hides scratchpads and pinned windows.

- Click a window to focus it and close the overview.
- Click a card's close button, or middle-click the card, to close the window.
- Drag a window to move it to another workspace.
- Use the wheel to navigate vertically and Shift+wheel horizontally.
- Hold the middle button to pan the filmstrip across the workspace axis and step workspace rows along it.
- With `right_button_pan = true`, hold the right button and drag to navigate the same way.
- Use a four-finger swipe up to open the overview and down to close it, or bind other directions in [touchpad gestures](input.md#touchpad-gestures).

Two-finger scrolling and three-finger swipes navigate continuously. Movement along the output's [workspace axis](workspaces-configuration.md#workspace-axis) moves between workspaces. Movement across it pans a scrolling workspace preview. Dwindle and Master layouts have no strip to pan.

While a window card drag is held, scrolling stays live and both dimensions use the same mechanic: two-finger travel pans the layout strip across the workspace axis and the workspace rows along it, and holding the dragged card near a screen edge slides whichever dimension runs toward it with [drag edge scroll](pointer-and-focus.md#drag-edge-scroll) (the strip at its ends, the workspace rows at theirs). The rows never step to another workspace under the hold; releasing drops the window on the workspace under the pointer, which then becomes active.

Touchpad `natural_scroll` controls gesture direction. The horizontal and vertical overview factors adjust gesture distance and wheel sensitivity without changing application scrolling.

#### Which window actions act on

One card carries the full focused-border color while the overview is open. It is the target for focus, close, and other window actions. Each other workspace keeps a fainter marker showing which card will receive focus when selected.

The current output follows the cursor. Output-changing actions move the cursor to their destination as usual.

#### Keyboard shortcuts

Normal `[keybinds]` remain active in the overview. Directional focus actions select neighboring cards, and workspace or output actions keep their normal fallback behavior.

Shortcut badges provide direct, unmodified key sequences for visible window cards. When there are more cards than keys, Umbriel creates multi-key labels. Backspace removes the last key from a pending sequence. Escape clears the sequence first and closes the overview when no sequence is pending.

Set `shortcuts = false` to disable badges. A normal keybind takes precedence over a badge. `shortcut_keys` must contain at least two unique printable ASCII characters.

### Move windows

Drag a window onto another workspace preview to move it. In a dynamic workspace list, dropping into a gap creates a workspace at that position. Static workspace inventories accept drops only onto existing previews.

The destination layout shows an insertion preview before the drop. Empty dynamic workspaces may disappear immediately after their last window is moved or closed.

### Appearance

Overview cards reuse each window's borders, corner radius, opacity, blur, and color presentation. Shortcut badges use `colors.overview.badge`. Close buttons match the title-bar close button: its size, corner radius, glyph and `button_glyph` visibility, background setting, hover and press tint, and colors (`colors.title_bar.close`, `close_glyph`, and `close_glyph_hover`). Title pills use `colors.background` and `colors.text_primary` with the title-bar font.

Configure overview colors under [`[colors.overview]`](appearance.md#overview-colors).
