#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d /tmp/27anims-tests.XXXXXX)
trap 'rm -rf "$test_dir"' EXIT
test_sdk=$(xcrun --sdk macosx --show-sdk-path)
xcrun clang -fobjc-arc -Wall -Wextra -Werror -isysroot "$test_sdk" \
    -framework Foundation -framework CoreGraphics tests/compatibility.m -o "$test_dir/compatibility"
"$test_dir/compatibility"
xcrun clang -std=c11 -Wall -Wextra -Werror -isysroot "$test_sdk" \
    tests/reborn-corner-reset.c -o "$test_dir/reborn-corner-reset"
"$test_dir/reborn-corner-reset"
