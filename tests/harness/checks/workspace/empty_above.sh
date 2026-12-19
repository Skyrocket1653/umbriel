#!/usr/bin/env bash
# empty_above keeps distinct leading and trailing empty workspaces. Moving the active leading empty workspace must
# preserve that inventory and renumber every surviving workspace.
set -euo pipefail

readonly WORKSPACE="${UMBRIEL_WORKSPACE_CLIENT:-./build-debug/tests/workspace-client}"

workspace_names() {
  "$WORKSPACE" --all | cut -f2 | sort -n | paste -sd ' ' -
}

workspace_name_for_window() {
  local workspace_id
  workspace_id=$("$UMBRIEL" windows --json | jq -r '.[0].workspace')
  "$WORKSPACE" --all | awk -F'\t' -v id="$workspace_id" '$1 == id { print $2 }'
}

printf '\n[workspaces]\nempty_above = true\n' >> "$UMBRIEL_CONFIG"
"$UMBRIEL" msg config-reload > /dev/null

foot --title=empty-above-view sh -c 'sleep 120' > /dev/null 2>&1 &
for _ in $(seq 40); do
  [[ $("$UMBRIEL" windows --json | jq 'length') -eq 1 ]] && break
  sleep 0.1
done
if [[ $("$UMBRIEL" windows --json | jq 'length') -ne 1 ]]; then
  echo "expected one window, got: $("$UMBRIEL" windows --json)"
  exit 1
fi
if [[ $(workspace_names) != "1 2 3" || $(workspace_name_for_window) != "2" ]]; then
  echo "mapped view did not land between both empty sentinels: names=$(workspace_names), view=$(workspace_name_for_window)"
  exit 1
fi

"$UMBRIEL" msg workspace-switch --index 1 > /dev/null
"$UMBRIEL" msg workspace-move-down > /dev/null

if [[ $(workspace_names) != "1 2 3" ]]; then
  echo "moving the leading empty workspace left stale or duplicate names: $(workspace_names)"
  exit 1
fi
if [[ $("$WORKSPACE") != "3" || $(workspace_name_for_window) != "2" ]]; then
  echo "workspace identities were not renumbered after the move: active=$("$WORKSPACE"), view=$(workspace_name_for_window)"
  exit 1
fi

# Insert relative to the occupied row while the leading and trailing empty rows are present.
"$UMBRIEL" msg workspace-switch --index 2 > /dev/null
before=$("$UMBRIEL" workspaces --json)
"$UMBRIEL" msg workspace-insert-above > /dev/null
"$UMBRIEL" workspaces --json | jq -e --argjson before "$before" '
  .[0].id == $before[0].id and
  (.[1] | .active and .index == 2 and .occupied == false) and
  .[2].id == $before[1].id
' > /dev/null

"$UMBRIEL" msg workspace-switch --index 3 > /dev/null
for _ in $(seq 40); do
  [[ $(workspace_names) == "1 2 3" ]] && break
  sleep 0.05
done
[[ $(workspace_names) == "1 2 3" ]]
"$UMBRIEL" msg workspace-insert-below > /dev/null
"$UMBRIEL" workspaces --json | jq -e --argjson before "$before" '
  .[1].id == $before[1].id and
  (.[2] | .active and .index == 3 and .occupied == false and .id != $before[2].id)
' > /dev/null

echo "empty_above preserves its leading sentinel and renumbers after workspace movement and insertion"
