#!/usr/bin/env bash
set -e

TMP_DIR=$(mktemp -d)
REPO_DIR="$TMP_DIR/glTF-Sample-Assets"

git clone --depth 1 --filter=blob:none --sparse https://github.com/KhronosGroup/glTF-Sample-Assets.git "$REPO_DIR"
git -C "$REPO_DIR" sparse-checkout set Models/DamagedHelmet/glTF Models/Sponza/glTF

mkdir -p assets/models
rm -rf assets/models/DamagedHelmet assets/models/Sponza
cp -R "$REPO_DIR/Models/DamagedHelmet/glTF" assets/models/DamagedHelmet
cp -R "$REPO_DIR/Models/Sponza/glTF" assets/models/Sponza

rm -rf "$TMP_DIR"
echo "Models downloaded to assets/models"