#!/usr/bin/env bash
# Run by Actions after the Windows and macOS builds and checks succeed.
set -euo pipefail
: "${GITHUB_REPOSITORY:?Set GITHUB_REPOSITORY}"
: "${GITHUB_SHA:?Set GITHUB_SHA}"

shopt -s nullglob
installers=(dist/*-setup.exe)
plugins=(dist/*-vst3-windows-x64.zip)
sources=(dist/*-source.zip)
if (( ${#installers[@]} != 1 || ${#plugins[@]} != 1 || ${#sources[@]} != 1 )); then
  echo 'Expected one Windows installer, VST3 ZIP, and matching source ZIP.' >&2
  exit 1
fi
test -s dist/SHA256SUMS.txt
test -s dist/QUICKSTART.txt
test -s dist/glitchline-macOS.zip
(cd dist && sha256sum glitchline-macOS.zip >> SHA256SUMS.txt)

notes="${RUNNER_TEMP:-/tmp}/glitchline-release-notes.md"
cat > "$notes" <<EOF
Built from commit ${GITHUB_SHA}.

- **glitchline-*-windows-x64-setup.exe**: Windows 10/11 x64 installer for the VST3 plugin and optional standalone app.
- **glitchline-*-vst3-windows-x64.zip**: VST3 bundle for manual installation.
- **glitchline-macOS.zip** contains the VST3, Audio Unit, and standalone app for Apple Silicon and Intel. Install the .component in ~/Library/Audio/Plug-Ins/Components for Logic Pro and GarageBand.
- **glitchline-*-source.zip**: matching project and dependency source.
- **SHA256SUMS.txt**: download checksums.

This rolling release is replaced after every successful push to main. Windows binaries are unsigned.
EOF

# Replace the release and tag so a version change cannot leave stale assets.
if gh release view latest --repo "$GITHUB_REPOSITORY" > /dev/null 2>&1; then
  gh release delete latest --repo "$GITHUB_REPOSITORY" --cleanup-tag --yes
fi
# Also handle a tag left behind by an interrupted publication.
if gh api "repos/$GITHUB_REPOSITORY/git/ref/tags/latest" > /dev/null 2>&1; then
  gh api --method DELETE "repos/$GITHUB_REPOSITORY/git/refs/tags/latest"
fi
gh release create latest \
  --repo "$GITHUB_REPOSITORY" \
  --target "$GITHUB_SHA" \
  --title "latest" \
  --notes-file "$notes" \
  --latest \
  "${installers[@]}" "${plugins[@]}" "${sources[@]}" \
  dist/glitchline-macOS.zip dist/SHA256SUMS.txt dist/QUICKSTART.txt
