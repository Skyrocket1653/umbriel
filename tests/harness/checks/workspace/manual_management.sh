#!/usr/bin/env bash
# Manual growable inventories preserve empty rows, support explicit insert/move/delete, and restore automatic
# management on reload without losing the occupied workspace.
set -euo pipefail

readonly BASELINE="$(< "$UMBRIEL_CONFIG")"

msg() {
  "$UMBRIEL" msg "$@" > /dev/null
}

write_config() {
  printf '%s\n\n[workspaces]\ndynamic = %s\nempty_above = true\n' "$BASELINE" "$1" > "$UMBRIEL_CONFIG"
  msg config-reload
  "$UMBRIEL" settle
}

inventory() {
  "$UMBRIEL" workspaces --json
}

expect_count_active() {
  "$UMBRIEL" settle
  local state
  state=$(inventory)
  if ! jq -e --argjson count "$1" --argjson active "$2" \
      'length == $count and ([.[] | select(.active) | .index] == [$active])' <<< "$state" > /dev/null; then
    echo "expected $1 workspaces with $2 active: $state"
    exit 1
  fi
}

active_id() {
  inventory | jq -r '.[] | select(.active) | .id'
}

expect_rejected() {
  if msg "$@" 2>/dev/null; then
    echo "unexpected success: $*"
    exit 1
  fi
}

write_config false
expect_count_active 1 1
initial_id=$(active_id)
expect_rejected workspace-delete
msg window-move-to-new-workspace-below  # No focused window: no insertion.
expect_count_active 1 1

msg workspace-insert-below
expect_count_active 2 2
empty_id=$(active_id)
msg workspace-switch --index 1
expect_count_active 2 1
[[ $(active_id) == "$initial_id" ]]

foot --title=manual-workspace-window sh -c 'sleep 120' > /dev/null 2>&1 &
for _ in $(seq 60); do
  [[ $("$UMBRIEL" windows --json | jq 'length') == 1 ]] && break
  sleep 0.1
done
[[ $("$UMBRIEL" windows --json | jq 'length') == 1 ]]
expect_count_active 2 1
window_id=$("$UMBRIEL" windows --json | jq -r '.[0].id')

check_window_location() {
  [[ $("$UMBRIEL" windows --json | jq -r --arg id "$window_id" '.[] | select(.id == $id) | .workspace') == "$(active_id)" ]]
}

msg window-move-to-new-workspace-above
expect_count_active 3 1
check_window_location
first_move_id=$(active_id)
msg window-move-to-new-workspace-below
expect_count_active 4 2
check_window_location
second_move_id=$(active_id)
[[ $second_move_id != "$first_move_id" ]]
expect_rejected workspace-delete
expect_count_active 4 2

msg workspace-switch --index 3
[[ $(active_id) == "$initial_id" ]]
msg workspace-delete
expect_count_active 3 2
[[ $(active_id) == "$second_move_id" ]]
check_window_location
inventory | jq -e --arg id "$empty_id" 'any(.[]; .id == $id)' > /dev/null

msg workspace-insert-above
expect_count_active 4 2
msg workspace-switch --index 3
[[ $(active_id) == "$second_move_id" ]]
expect_count_active 4 3

write_config true
expect_count_active 3 2
[[ $(active_id) == "$second_move_id" ]]
check_window_location

# The move-and-follow action also keeps the destination alive under automatic pruning.
msg window-move-to-new-workspace-below
expect_count_active 3 2
check_window_location
[[ $(active_id) != "$second_move_id" ]]

echo "manual insert/move/delete, retained empty rows, and automatic cleanup work"
