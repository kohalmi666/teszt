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
git clone "$SDK_URL" "$SDK_DIR"
git -C "$SDK_DIR" checkout --detach "$SDK_REV"

actual="$(git -C "$SDK_DIR" rev-parse HEAD)"
if [[ "$actual" != "$SDK_REV" ]]; then
  echo "HIBA: az SDK commit nem egyezik a rögzített verzióval." >&2
  exit 1
fi

cp "$ROOT_DIR/config/board/BoardConfig-SPI_NAND-Buildroot-RV1103_Luckfox_Pico_Plus-IPC.mk" "$SDK_DIR/.BoardConfig.mk"
cp "$ROOT_DIR/config/buildroot/luckfox_pico_defconfig" "$SDK_DIR/sysdrv/tools/board/buildroot/luckfox_pico_defconfig"

PATCH_FILES=(
  "$ROOT_DIR/patches/kernel/0001-rv1103-pico-plus-enable-i2c3-m1-400khz.patch"
  "$ROOT_DIR/patches/kernel/0002-rv1103-pico-plus-enable-watchdog.patch"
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
echo "Saját board config és Buildroot defconfig bemásolva."
echo "A firmware build előtt ellenőrizd a docs/BUILD.md és docs/HARDWARE.md fájlokat."
