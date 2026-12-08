#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SDK_DIR="${SDK_DIR:-${ROOT_DIR}/work/luckfox-pico}"

if [[ ! -x "$SDK_DIR/build.sh" ]]; then
  echo "HIBA: nem található az SDK build.sh: $SDK_DIR" >&2
  echo "Előbb futtasd: ./scripts/bootstrap-sdk.sh" >&2
  exit 1
fi

if [[ ! -f "$SDK_DIR/.BoardConfig.mk" ]]; then
  echo "HIBA: hiányzik az előkészített .BoardConfig.mk" >&2
  exit 1
fi

EXTERNAL_DIR="$ROOT_DIR/buildroot-external"
for required in external.desc Config.in external.mk; do
  if [[ ! -f "$EXTERNAL_DIR/$required" ]]; then
    echo "HIBA: hiányos Buildroot external tree: $EXTERNAL_DIR/$required" >&2
    exit 1
  fi
done

# A vendor build.sh -> project/build.sh -> sysdrv/Makefile lánc örökli ezt
# a környezeti változót; Buildroot az első defconfig híváskor rögzíti.
export BR2_EXTERNAL="$EXTERNAL_DIR"

cd "$SDK_DIR"
./build.sh all

# Ensure the vendor camera/media userspace is absent while non-video apps survive.
bash "$ROOT_DIR/scripts/verify-video-disabled.sh" "$SDK_DIR"

# A Buildroot target rootfsből külön előállítjuk a hét újrafordított binárist.
bash "$ROOT_DIR/scripts/export-external-bin.sh"
