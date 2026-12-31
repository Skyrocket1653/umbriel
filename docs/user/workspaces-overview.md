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
close_buttons = true
shortcut_keys = "1234567890"
right_button_pan = false
fullscreen_focus_border = true

[overview.navigation_controls]
enabled = true
anchor = "bottom_right"
layout = "grid"
grid_order = ["up", "right", "down", "left"]
opacity = 1.0
blur = false
blur_strength = 1.0
button_size = 32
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
| `close_buttons`            | `true`         | Show a close button on each card.                            |
| `shortcut_keys`            | `"1234567890"` | Preferred keys for shortcut badges.                          |
| `right_button_pan`         | `false`        | Also navigate the overview with a right-button drag.         |
| `fullscreen_focus_border`  | `true`         | Draw an accent focus ring around fullscreen previews and reserve workspace band padding for it. |

Background blur uses `[appearance.blur]`. Workspace previews cast a shadow according to `[appearance.shadow]`. An explicitly configured `colors.overview.workspace_background` is the shared base color of the focused desktop and its overview band. If the key is omitted, the normal desktop retains its original backdrop fallback. Wallpapers draw over that color, and output-sized wallpapers repeat across the overview band without changing their preview zoom. With background blur disabled, `colors.backdrop` appears between the bands instead of the real desktop wallpaper. Set `workspace_wallpaper = false` for solid-color overview bands, and use `colors.overview.background_tint = "#00000000"` for an untinted backdrop. Explicit background blur retains its wallpaper source.

Every key except `zoom`, the two scroll factors, `right_button_pan`, `fullscreen_focus_border` and `navigation_controls` also applies to the [spread overview](spread-overview.md#settings), which has its own `[overview.spread]` table.

### Navigation controls

The four navigation controls are enabled by default on each output in the workspace overview only.
Set `enabled = false` to hide them.
A click focuses a neighboring window, keeping the overview open. At the end of the layout, a direction along the
workspace axis selects the next or previous workspace, retaining its last focused window. Other edge clicks do
nothing. Clicking and releasing on different buttons cancels the action; the control does not receive card drags.

`anchor` accepts `top_left`, `top`, `top_right`, `left`, `center`, `right`, `bottom_left`, `bottom`,
`bottom_right` or `custom`. Custom `x` and `y` specify the upper-left corner of the control in logical pixels relative
to the output's usable area, clamped within it. `button_size`, `gap` and `margin` are logical pixels.
The controls use existing title-bar background and primary text colors, with no new palette required.
Choose `layout = "grid"` (default) for a compact two-by-two grid or `layout = "dpad"` for the original
directional arrangement. Set `grid_order` to four distinct directions in row-major order: top-left, top-right,
bottom-left, bottom-right. All four of `"up"`, `"right"`, `"down"` and `"left"` must appear exactly once.
Invalid orders are ignored with a configuration warning. The order has no effect on the D-pad layout.
The buttons retain their directional actions in every arrangement:

```text
dpad          grid
    ↑         ↑ →
  ← ↓ →       ↓ ←
```

All anchors, custom coordinates, button sizes, spacing and margins work with both layouts.
`opacity` sets the overall opacity of the buttons (0 to 1; zero also disables their input).
Set `blur = true` to blur the content directly behind the rounded buttons independently of desktop/window
blur; `blur_strength` (0 to 1) controls the strength. The blur uses the radius, passes and other tuning from
`[appearance.blur]`. Lower the opacity if you want to see the blurred backdrop through the buttons.

Fullscreen cards can round while entering the workspace overview, returning to square
on exit. They obey `appearance.corner_clip`. The `content` mode clips only the mirror, while `border`
leaves the entire client rectangular and rounds an exterior ring. In border mode unfocused fullscreen previews also
get their unfocused frame when space permits; the active one uses `colors.accent_primary` or the configured outside
chalk pattern. Actual fullscreen geometry is unchanged. The configured minimum frame width is scaled with the zoom;
if the inter-workspace gap is too small, the preview radius is reduced, and the ring width is capped by the available
padding. The projected outer edges of a single-tile scrolling column determine its preview's extent along the
strip, including fullscreen columns. The cross-axis frame may use workspace band padding, so it does not force
unnecessary shrinking along the scrolling axis. Stacked columns and other layouts retain a conservative fit on
both axes. Mirrors preserve their aspect ratio without cropping or reconfiguring client content. Both sides of the
workspace band gain padding along the workspace axis using the scaled layout gap and
effective global border width, capped at one quarter of the inter-workspace gap per side. Wallpaper retains its
original preview scale and the extra padding is filled by the workspace background. Set
`fullscreen_focus_border = false` for unextended bands (no exterior fullscreen-preview ring in border mode).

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
