#!/usr/bin/env bash
# The overview controls move focus and rows without closing the overview or moving the cursor.
set -euo pipefail
source "$UMBRIEL_HARNESS_LIB"

cat >> "$UMBRIEL_CONFIG" <<'CONFIG'
[animation]
enabled = false
[layout.scrolling]
default_extent_fraction = 0.5
[output."HEADLESS-1"]
workspace_axis = "vertical"
workspaces = ["ONE", "TWO"]
[overview]
shortcuts = false
[overview.navigation_controls]
enabled = true
anchor = "custom"
x = 20
y = 20
button_size = 32
gap = 4
CONFIG
"$UMBRIEL" msg config-reload > /dev/null

open() {
  "$UMBRIEL_UNMAP_CLIENT" "$1" 400 300 > "$UMBRIEL_RUNTIME_DIR/$1.log" 2>&1 &
  await_window "$1"
}
focus() {
  "$UMBRIEL" msg window-focus "$(window_by_title "$1" | jq -r .id)" > /dev/null
}
assert_focus() {
  "$UMBRIEL" settle
  "$UMBRIEL" windows --json | jq -e --arg title "$1" 'any(.[]; .title == $title and .active)' > /dev/null
}
click() {
  "$UMBRIEL_POINTER_CLIENT" 1280 720 move "$1" "$2" click 272
  "$UMBRIEL" settle
}
"$UMBRIEL" msg workspace-switch ONE > /dev/null
open first
open second
"$UMBRIEL" msg workspace-switch TWO > /dev/null
open third
"$UMBRIEL" msg workspace-switch ONE > /dev/null
focus first
"$UMBRIEL" msg overview-open > /dev/null
"$UMBRIEL" settle

# Buttons at x=36/72/108 and y=36/72; click right, then left.
click 108 72
assert_focus second
click 36 72
assert_focus first
# A press released over another arrow must not activate either one.
"$UMBRIEL_POINTER_CLIENT" 1280 720 move 108 72 press 272 move 72 72 release 272
assert_focus first
click 72 72
assert_focus third
click 72 36
assert_focus first
"$UMBRIEL" msg overview-close > /dev/null
"$UMBRIEL" settle
assert_focus first
echo "overview controls focus neighbours, cross workspace boundaries, and cancel mismatched releases"
