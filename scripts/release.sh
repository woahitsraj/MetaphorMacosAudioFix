#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tag="v${1:?Pass a version}"
commit=$(git rev-parse HEAD)
[[ -z "$(git status --porcelain)" && "$(git ls-remote origin refs/heads/main | cut -f1)" == "$commit" ]] ||
  { echo 'Start from a clean checkout of the published main branch.'; exit 1; }
./scripts/notarize.sh "$1"
./scripts/verify.sh "$tag"
repo=$(gh repo view --json url --jq .url)
name=MetaphorAudioFix
cat > dist/notes.md <<NOTES
**[Download for Mac (.dmg)]($repo/releases/download/$tag/$name.dmg)** · [ZIP]($repo/releases/download/$tag/$name.zip) · [Installation guide]($repo/blob/$tag/README.md#install)

The macOS companion is signed with Developer ID and notarized by Apple. To update from the [dedicated settings release](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/tag/v0.3.1), quit Steam and replace only **metaphor-audio/FollowOutput.dylib**. The Windows plugin and loader need no update. Thanks to [blorp8813](https://github.com/blorp8813/Metaphor-ReFantazio-Complete-Audio-Patch) for the audio recovery logic.

The disk image includes Apple’s notarization ticket. The ZIP contains the same signed Mac code. macOS may still ask you to confirm opening a download.
NOTES
gh release create "$tag" "dist/$name".{zip,dmg}{,.sha256} --draft --target "$commit" \
  --title "MetaphorAudioFix $tag · Apple notarization" --notes-file dist/notes.md
git push origin "$commit:refs/tags/$tag"
