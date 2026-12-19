#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/macos
clang -arch x86_64 -mmacosx-version-min=15.0 -O2 -Wall -Werror -fblocks -dynamiclib macos/FollowOutput.c \
  -framework CoreFoundation -framework CoreAudio -framework AudioToolbox \
  -install_name @rpath/FollowOutput.dylib -o build/macos/FollowOutput.dylib
codesign -s - -f build/macos/FollowOutput.dylib
