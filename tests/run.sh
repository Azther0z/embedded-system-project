#!/bin/sh
set -eu
repo_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$repo_dir/project/Core/Inc" \
  "$repo_dir/project/Core/Src/room_guard_alarm.c" \
  "$repo_dir/tests/test_alarm.c" -o "$test_dir/test_alarm"
"$test_dir/test_alarm"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$repo_dir/project/Core/Inc" \
  "$repo_dir/project/Core/Src/room_guard.c" \
  "$repo_dir/tests/test_room_guard.c" -o "$test_dir/test_room_guard"
"$test_dir/test_room_guard"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$repo_dir/esp32/room_guard_cloud" \
  "$repo_dir/tests/test_cloud_telemetry.c" -o "$test_dir/test_cloud_telemetry"
"$test_dir/test_cloud_telemetry"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$repo_dir/esp32/room_guard_cloud" \
  -I"$repo_dir/project/Core/Inc" \
  "$repo_dir/project/Core/Src/room_guard.c" \
  "$repo_dir/tests/test_uart_frame.c" -o "$test_dir/test_uart_frame"
"$test_dir/test_uart_frame"

"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$repo_dir/project/Core/Inc" \
  "$repo_dir/tests/test_filter.c" -o "$test_dir/test_filter"
"$test_dir/test_filter"

"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic \
  -I"$repo_dir/esp32/room_guard_cloud" -I"$repo_dir/project/Core/Inc" \
  "$repo_dir/project/Core/Src/room_guard_alarm.c" \
  "$repo_dir/tests/test_control.c" -o "$test_dir/test_control"
"$test_dir/test_control"
