#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SDK_DIR="${SDK_DIR:-${ROOT_DIR}/work/luckfox-pico}"
BR2_DIR="${BR2_DIR:-${SDK_DIR}/sysdrv/source/buildroot/buildroot-2023.02.6}"
DEFCONFIG="${DEFCONFIG:-${SDK_DIR}/sysdrv/tools/board/buildroot/luckfox_pico_defconfig}"
EXTERNAL_DIR="$ROOT_DIR/buildroot-external"
OUT_DIR="${BR2_TEST_OUTPUT:-${BR2_DIR}/output-external-test}"

for path in "$SDK_DIR/build.sh" "$BR2_DIR/Makefile" "$DEFCONFIG" \
            "$EXTERNAL_DIR/external.desc" "$EXTERNAL_DIR/Config.in" "$EXTERNAL_DIR/external.mk"; do
  if [[ ! -e "$path" ]]; then
    echo "HIBA: hiányzó szükséges fájl: $path" >&2
    exit 1
  fi
done

if [[ -e "$OUT_DIR/.config" ]]; then
  echo "HIBA: a teszt Buildroot output már konfigurálva van: $OUT_DIR" >&2
  echo "A teszt nem írja felül. Adj meg másik BR2_TEST_OUTPUT útvonalat," >&2
  echo "vagy töröld kézzel a korábbi teszt output könyvtárat." >&2
  exit 1
fi

mkdir -p "$OUT_DIR"
export BR2_EXTERNAL="$EXTERNAL_DIR"

make -C "$BR2_DIR" O="$OUT_DIR" \
  BR2_EXTERNAL="$BR2_EXTERNAL" \
  BR2_DEFCONFIG="$DEFCONFIG" defconfig

make -C "$BR2_DIR" O="$OUT_DIR" \
  BR2_EXTERNAL="$BR2_EXTERNAL" olddefconfig

echo
echo "=== Külső Buildroot konfiguráció ellenőrzése ==="
grep -E '^(BR2_PACKAGE_(HANGD|TINYALSA_CUSTOM|MINIMP3|MBEDTLS|MOSQUITTO))=' "$OUT_DIR/.config" || true

for package in tinyalsa-custom minimp3 hangd; do
  echo
  echo "=== Buildroot package: $package ==="
  make -C "$BR2_DIR" O="$OUT_DIR" \
    BR2_EXTERNAL="$BR2_EXTERNAL" "$package"
done

echo
echo "Sikeres csomagfordítások. Output: $OUT_DIR"
echo "A teljes firmware és a hardveres működés ettől még nincs tesztelve."
