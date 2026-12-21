#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${SIGN_ID:?Set SIGN_ID}" "${NOTARY_PROFILE:?Set NOTARY_PROFILE}"
tag="v${1:?Pass a version}"
[[ "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]
name=MetaphorAudioFix
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
/usr/bin/arch -arm64 /bin/bash ./build-windows.sh
./macos/build.sh
./scripts/package-release.sh "$tag"
ditto -x -k "dist/$name.zip" "$tmp"
root="$tmp/MetaphorAudioFix-$tag"
sign() {
  codesign --force --sign "$SIGN_ID" --timestamp --options runtime "$1"
  codesign --verify --strict "$1"
}
notarize() {
  xcrun notarytool submit "$1" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$2"
  xcrun stapler validate "$2"
}
sign "$root/NotProton/metaphor-audio/FollowOutput.dylib"
dmg="dist/$name.dmg"
hdiutil create -quiet -ov -format UDZO -fs HFS+ -volname "Metaphor Audio Fix" -srcfolder "$root" "$dmg"
codesign --force --sign "$SIGN_ID" --timestamp "$dmg"
notarize "$dmg" "$dmg"
ditto -c -k --norsrc --keepParent "$root" "$tmp/signed.zip"
mv "$tmp/signed.zip" "dist/$name.zip"
cd dist
for file in "$name.zip" "$name.dmg"; do
  shasum -a 256 "$file" > "$file.sha256"
done
