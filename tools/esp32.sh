#!/bin/sh
set -eu
repo_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$repo_dir"
cli="$repo_dir/.tools/arduino/arduino-cli"
config="$repo_dir/.tools/arduino-cli.yaml"
if [ ! -x "$cli" ] || [ ! -f "$config" ]; then
  echo 'Project-local Arduino CLI is missing. See docs/esp32-cloud.md.' >&2
  exit 1
fi
# User-reported N16R8: quad flash, octal PSRAM. The serial console is
# routed through the detected USB-UART bridge, using UART0.
fqbn='esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,USBMode=hwcdc,CDCOnBoot=default'
sketch="$repo_dir/esp32/room_guard_cloud"
case "${1:-}" in
  ports)
    exec "$cli" --config-file "$config" board list
    ;;
  compile-check)
    # No real credentials are copied into the check build, even if present.
    stage="$repo_dir/.build/compile-check/room_guard_cloud"
    mkdir -p "$stage"
    cp "$sketch/room_guard_cloud.ino" "$sketch/telemetry.h" "$sketch/uart_frame.h" "$sketch/control.h" "$stage/"
    cp "$sketch/secrets.example.h" "$stage/secrets.h"
    exec "$cli" --config-file "$config" compile --fqbn "$fqbn" \
      --build-path "$repo_dir/.build/esp32-check" "$stage"
    ;;
  build)
    if [ ! -f "$sketch/secrets.h" ]; then
      echo 'Missing local secrets.h; follow docs/esp32-cloud.md.' >&2
      exit 1
    fi
    exec "$cli" --config-file "$config" compile --fqbn "$fqbn" \
      --build-path "$repo_dir/.build/esp32-configured" "$sketch"
    ;;
  *)
    echo 'Usage: sh tools/esp32.sh {ports|compile-check|build}' >&2
    exit 2
    ;;
esac
