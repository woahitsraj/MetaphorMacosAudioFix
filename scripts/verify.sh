#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tag=${1:?Pass a version tag}
name=MetaphorAudioFix
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
verify() {
  codesign --verify --strict --check-notarization -R='anchor apple generic and certificate leaf[field.1.2.840.113635.100.6.1.13] exists and certificate leaf[subject.OU] = "7HF3FFL9S6"' "$1"
}
(cd dist && shasum -a 256 -c "$name.dmg.sha256" "$name.zip.sha256")
verify "dist/$name.dmg"
xcrun stapler validate "dist/$name.dmg"
ditto -x -k "dist/$name.zip" "$tmp"
root="$tmp/MetaphorAudioFix-$tag"
verify "$root/NotProton/metaphor-audio/FollowOutput.dylib"
lipo "$root/NotProton/metaphor-audio/FollowOutput.dylib" -verify_arch x86_64
cmp README.md "$root/README.md"
cmp LICENSE "$root/LICENSE"
cmp macos/metaphor-audio.conf "$root/NotProton/metaphor-audio.conf"
for file in MetaphorAudioFix.asi libwinpthread-1.dll winmm.dll; do
  test -s "$root/$file"
done
cmp MetaphorAudioFix.ini "$root/MetaphorAudioFix.ini"
