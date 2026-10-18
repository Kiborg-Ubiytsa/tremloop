#!/bin/bash
# Скачать свежую зелёную сборку из GitHub Actions и открыть — без предупреждения Gatekeeper.
# Файлы, скачанные через gh, не получают метку карантина, поэтому macOS не спрашивает про «вредоносное ПО».
#
#   tools/get-build.sh          — сборка текущей ветки (или main)
#   tools/get-build.sh v0.2     — сборка ветки v0.2
set -euo pipefail
REPO=Kiborg-Ubiytsa/tremloop
BRANCH=${1:-$(git rev-parse --abbrev-ref HEAD 2>/dev/null || echo main)}
RUN=$(gh run list --repo "$REPO" --branch "$BRANCH" --status success --limit 1 --json databaseId -q '.[0].databaseId')
if [ -z "$RUN" ]; then echo "Нет зелёной сборки для ветки $BRANCH"; exit 1; fi
DIR=$(mktemp -d)
echo "Скачиваю сборку $RUN (ветка $BRANCH)…"
gh run download "$RUN" --repo "$REPO" -n TREMOLOOP-macos-arm64 -D "$DIR"
ditto -x -k "$DIR/TREMOLOOP-macos-arm64.zip" "$DIR"
xattr -dr com.apple.quarantine "$DIR/TREMOLOOP.app" 2>/dev/null || true
mkdir -p "$HOME/Applications"
rm -rf "$HOME/Applications/TREMOLOOP.app"
ditto "$DIR/TREMOLOOP.app" "$HOME/Applications/TREMOLOOP.app"
echo "Готово: ~/Applications/TREMOLOOP.app"
open "$HOME/Applications/TREMOLOOP.app"
