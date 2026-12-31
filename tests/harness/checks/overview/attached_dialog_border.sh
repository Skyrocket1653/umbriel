#!/usr/bin/env bash
# An attached file-picker-style dialog keeps its own chalk border over the parent's overview card.
set -euo pipefail

cat >> "$UMBRIEL_CONFIG" <<'TOML'
[animation]
enabled = false
[appearance]
border_width = 4
corner_radius = 0
[appearance.blur]
enabled = false
[appearance.shadow]
enabled = false
[colors.border]
focused = "#000000FF"
unfocused = "#000000FF"
[general]
attach_modal_dialogs = true
[overview]
zoom = 0.4
[[window_rule]]
match.is_floating = true
match.is_dialog = true
border.style = "chalk"
border.placement = "outside"
border.chalk = { background = "#000000FF", foreground = ["#FF00FFFF"] }
TOML
"$UMBRIEL" msg config-reload > /dev/null

TRANSIENT_SUITE=1 TRANSIENT_MODAL=1 TRANSIENT_PARENT_SIZE=640x480 \
  "$UMBRIEL_UNMAP_CLIENT" overview-file-picker 300 200 > "$UMBRIEL_RUNTIME_DIR/file-picker.log" 2>&1 &
picker_pid=$!

dialog_is_ready() {
  "$UMBRIEL" windows --json | jq -e 'any(.[]; .title == "overview-file-picker" and .floating and .active)' > /dev/null
}
for _ in $(seq 80); do
  dialog_is_ready && break
  sleep 0.05
done
dialog_is_ready
parent_id=$("$UMBRIEL" windows --json | jq -er '.[] | select(.title == "transient-parent") | .id')
"$UMBRIEL" msg window-focus "$parent_id" > /dev/null
dialog_is_ready

border_pixels() {
  local image="$UMBRIEL_RUNTIME_DIR/dialog-border.png"
  "$UMBRIEL" settle > /dev/null
  grim -o HEADLESS-1 "$image"
  "$UMBRIEL_PIXEL_PROBE" "$image" count 'r > 0.65 && g < 0.05 && b > 0.65'
}

assert_border() {
  local phase=$1 pixels
  pixels=$(border_pixels)
  if ((pixels < 20)); then
    echo "$phase: expected magenta dialog border, found $pixels pixels"
    exit 1
  fi
}

assert_border desktop
"$UMBRIEL" msg overview-open > /dev/null
assert_border workspace-overview
"$UMBRIEL" msg overview-open spread > /dev/null
assert_border spread-overview

kill "$picker_pid"
wait "$picker_pid" || true
for _ in $(seq 80); do
  "$UMBRIEL" windows --json | jq -e 'all(.[]; .title != "overview-file-picker")' > /dev/null && break
  sleep 0.05
done
pixels=$(border_pixels)
if ((pixels != 0)); then
  echo "dialog removal left $pixels magenta pixels in overview"
  exit 1
fi
echo "attached dialog chalk border is visible on the desktop and in both overview modes"
