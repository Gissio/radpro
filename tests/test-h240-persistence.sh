#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
build_dir=$(mktemp -d "${TMPDIR:-$HOME/.cache/codex/tmp}/h240-persist.XXXXXX")
trap 'rm -f "$build_dir/rtc" "$build_dir/settings"; rmdir "$build_dir"' EXIT

"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -DCA32 -DH240 tests/h240-rtc.c -o "$build_dir/rtc"
"$build_dir/rtc"
"${CC:-cc}" -std=c11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -DH240 -DRADPRO_RAW_COUNTER -DH240_STANDBY_FLASH_WRITE -DKEYBOARD_5_KEYS \
    -DDISPLAY_320X240 -DDISPLAY_COLOR '-DSTRINGS="strings/fr.h"' \
    -Iplatform.io/lib/mcu-renderer tests/h240-settings.c -o "$build_dir/settings"
"$build_dir/settings"
