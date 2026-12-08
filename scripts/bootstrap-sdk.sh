#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SDK_DIR="${SDK_DIR:-${ROOT_DIR}/work/luckfox-pico}"
SDK_URL="https://github.com/LuckfoxTECH/luckfox-pico.git"
SDK_REV="824b817f889c2cbff1d48fcdb18ab494a68f69d1"

if [[ -e "$SDK_DIR" ]]; then
  echo "HIBA: a célkönyvtár már létezik: $SDK_DIR" >&2
  echo "Biztonsági okból nem törlöm és nem írom felül." >&2
  exit 1
fi

mkdir -p "$(dirname "$SDK_DIR")"
# Fetch only the pinned SDK commit. The full vendor history is not needed
# for a reproducible build and would waste CI time and disk space.
git init "$SDK_DIR"
git -C "$SDK_DIR" remote add origin "$SDK_URL"
git -C "$SDK_DIR" fetch --depth 1 origin "$SDK_REV"
git -C "$SDK_DIR" checkout --detach FETCH_HEAD

actual="$(git -C "$SDK_DIR" rev-parse HEAD)"
if [[ "$actual" != "$SDK_REV" ]]; then
  echo "HIBA: az SDK commit nem egyezik a rögzített verzióval." >&2
  exit 1
fi

BOARD_CONFIG_NAME="BoardConfig-SPI_NAND-Buildroot-RV1103_Luckfox_Pico_Plus-IPC.mk"
BOARD_CONFIG_DIR="$SDK_DIR/project/cfg/BoardConfig_IPC"
if [[ ! -d "$BOARD_CONFIG_DIR" ]]; then
  echo "HIBA: hiányzik a vendor board-config könyvtár: $BOARD_CONFIG_DIR" >&2
  exit 1
fi

# project/build.sh only sources .BoardConfig.mk when it is a symlink.
# Keep the board file in the vendor's canonical directory because its
# pre-build scripts are resolved relative to that directory.
cp "$ROOT_DIR/config/board/$BOARD_CONFIG_NAME" "$BOARD_CONFIG_DIR/$BOARD_CONFIG_NAME"
ln -s "project/cfg/BoardConfig_IPC/$BOARD_CONFIG_NAME" "$SDK_DIR/.BoardConfig.mk"
cp "$ROOT_DIR/config/buildroot/luckfox_pico_defconfig" "$SDK_DIR/sysdrv/tools/board/buildroot/luckfox_pico_defconfig"

VIDEO_OVERLAY_NAME="overlay-luckfox-video-disabled"
VIDEO_OVERLAY_SOURCE="$ROOT_DIR/config/board/overlay/$VIDEO_OVERLAY_NAME"
VENDOR_OVERLAY_ROOT="$BOARD_CONFIG_DIR/overlay"
if [[ ! -d "$VIDEO_OVERLAY_SOURCE" ]]; then
  echo "HIBA: hiányzik a saját video-tiltó overlay: $VIDEO_OVERLAY_SOURCE" >&2
  exit 1
fi
if [[ -e "$VENDOR_OVERLAY_ROOT/$VIDEO_OVERLAY_NAME" ]]; then
  echo "HIBA: a vendor overlay már létezik: $VENDOR_OVERLAY_ROOT/$VIDEO_OVERLAY_NAME" >&2
  exit 1
fi
mkdir -p "$VENDOR_OVERLAY_ROOT"
cp -a "$VIDEO_OVERLAY_SOURCE" "$VENDOR_OVERLAY_ROOT/"

PATCH_FILES=(
  "$ROOT_DIR/patches/kernel/0001-rv1103-pico-plus-enable-i2c3-m1-400khz.patch"
  "$ROOT_DIR/patches/kernel/0002-rv1103-pico-plus-enable-watchdog.patch"
  "$ROOT_DIR/patches/vendor/0001-disable-vendor-video-stack.patch"
)

# Először minden patch-et ellenőrzünk, és csak ezután alkalmazzuk őket.
for PATCH_FILE in "${PATCH_FILES[@]}"; do
  if [[ ! -f "$PATCH_FILE" ]]; then
    echo "HIBA: hiányzó kernel patch: $PATCH_FILE" >&2
    exit 1
  fi

  if ! git -C "$SDK_DIR" apply --check "$PATCH_FILE"; then
    echo "HIBA: a kernel patch nem alkalmazható tisztán: $PATCH_FILE" >&2
    echo "Egyetlen patch-et sem alkalmaztam." >&2
    exit 1
  fi
done

for PATCH_FILE in "${PATCH_FILES[@]}"; do
  git -C "$SDK_DIR" apply "$PATCH_FILE"
  echo "Alkalmazva: $(basename "$PATCH_FILE")"
done

echo "I2C3 M1: engedélyezve, 400 kHz."
echo "Hardveres watchdog: DTS-ben engedélyezve."

echo
echo "SDK előkészítve: $SDK_DIR"
echo "Commit: $actual"
echo "Saját board config a vendor board könyvtárába másolva."
echo ".BoardConfig.mk: relatív symlink a vendor board configra."
echo "Saját Buildroot defconfig bemásolva."
echo "A firmware build előtt ellenőrizd a docs/BUILD.md és docs/HARDWARE.md fájlokat."
