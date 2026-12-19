#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
version="${1:-dev}"
[[ "$version" =~ ^[a-zA-Z0-9][a-zA-Z0-9._-]*$ ]] || { echo "Invalid version" >&2; exit 1; }
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
root="$stage/MetaphorAudioFix-$version"
mkdir -p "$root/NotProton/metaphor-audio" dist
cp build/windows/package/{MetaphorAudioFix.asi,libwinpthread-1.dll,winmm.dll,Ultimate-ASI-Loader-LICENSE.txt} "$root/"
cp MetaphorAudioFix.ini README.md LICENSE "$root/"
cp external-minhook/LICENSE.txt "$root/MinHook-LICENSE.txt"
cp build/macos/FollowOutput.dylib "$root/NotProton/metaphor-audio/"
cp macos/metaphor-audio.conf "$root/NotProton/"

archive=MetaphorAudioFix.zip
(cd "$stage" && zip -qrX "$archive" "MetaphorAudioFix-$version")
mv "$stage/$archive" dist/
cd dist
if command -v sha256sum >/dev/null; then
  sha256sum "$archive" > "$archive.sha256"
else
  shasum -a 256 "$archive" > "$archive.sha256"
fi
echo "Created dist/$archive and dist/$archive.sha256"
