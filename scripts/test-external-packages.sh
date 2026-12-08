#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SDK_DIR="${SDK_DIR:-${ROOT_DIR}/work/luckfox-pico}"
SDK_SYSDRV="$SDK_DIR/sysdrv"
BR2_ARCHIVE="$SDK_SYSDRV/tools/board/buildroot/buildroot-2023.02.6.tar.gz"
TOOLCHAIN_GCC="$SDK_DIR/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibcgnueabihf-gcc"
BR2_PARENT="$SDK_SYSDRV/source/buildroot"
BR2_DIR="${BR2_TEST_SOURCE:-${BR2_PARENT}/buildroot-2023.02.6-external-test}"
DEFCONFIG="${DEFCONFIG:-${ROOT_DIR}/config/buildroot/luckfox_pico_defconfig}"
EXTERNAL_DIR="$ROOT_DIR/buildroot-external"
OUT_DIR="${BR2_TEST_OUTPUT:-${BR2_DIR}/output}"

for path in "$SDK_DIR/build.sh" "$BR2_ARCHIVE" "$TOOLCHAIN_GCC" "$DEFCONFIG" \
            "$EXTERNAL_DIR/external.desc" "$EXTERNAL_DIR/Config.in" "$EXTERNAL_DIR/external.mk"; do
  if [[ ! -e "$path" ]]; then
    echo "HIBA: hiányzó szükséges fájl: $path" >&2
    exit 1
  fi
done

BR2_SOURCE_DIR=""
if [[ -f "$BR2_DIR/Makefile" ]]; then
  BR2_SOURCE_DIR="$BR2_DIR"
elif [[ -f "$BR2_DIR/buildroot-2023.02.6/Makefile" ]]; then
  BR2_SOURCE_DIR="$BR2_DIR/buildroot-2023.02.6"
elif [[ -e "$BR2_DIR" ]]; then
  echo "HIBA: a Buildroot tesztforrás könyvtár már létezik, de nem található benne Buildroot Makefile: $BR2_DIR" >&2
  echo "Biztonsági okból nem törlöm és nem bontom ki újra." >&2
  exit 1
else
  mkdir -p "$BR2_DIR"
  tar -xzf "$BR2_ARCHIVE" --strip-components=1 -C "$BR2_DIR"
  if [[ -f "$BR2_DIR/Makefile" ]]; then
    BR2_SOURCE_DIR="$BR2_DIR"
  elif [[ -f "$BR2_DIR/buildroot-2023.02.6/Makefile" ]]; then
    BR2_SOURCE_DIR="$BR2_DIR/buildroot-2023.02.6"
  else
    echo "HIBA: a Buildroot kibontása után nem található Makefile: $BR2_DIR" >&2
    exit 1
  fi
fi

echo "Buildroot forráskönyvtár: $BR2_SOURCE_DIR"

if [[ -e "$OUT_DIR/.config" ]]; then
  echo "HIBA: a teszt Buildroot output már konfigurálva van: $OUT_DIR" >&2
  echo "A teszt nem írja felül. Adj meg másik BR2_TEST_OUTPUT útvonalat," >&2
  echo "vagy töröld kézzel a korábbi teszt output könyvtárat." >&2
  exit 1
fi

mkdir -p "$OUT_DIR"
export BR2_EXTERNAL="$EXTERNAL_DIR"

# Az izolált Buildroot forrásfája egy szinttel mélyebben van,
# mint a vendor SDK normál Buildroot könyvtára.
if [[ "$(grep -c '^BR2_TOOLCHAIN_EXTERNAL_PATH=' "$DEFCONFIG")" -ne 1 ]]; then
  echo "HIBA: a defconfigban nem található pontosan egy BR2_TOOLCHAIN_EXTERNAL_PATH sor." >&2
  exit 1
fi
TEST_DEFCONFIG="$OUT_DIR/test_defconfig"
sed 's|^BR2_TOOLCHAIN_EXTERNAL_PATH=.*|BR2_TOOLCHAIN_EXTERNAL_PATH="../../../../../tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf"|' \
  "$DEFCONFIG" > "$TEST_DEFCONFIG"

make -C "$BR2_SOURCE_DIR" O="$OUT_DIR" \
  BR2_EXTERNAL="$BR2_EXTERNAL" \
  BR2_DEFCONFIG="$TEST_DEFCONFIG" defconfig

make -C "$BR2_SOURCE_DIR" O="$OUT_DIR" \
  BR2_EXTERNAL="$BR2_EXTERNAL" olddefconfig

echo
echo "=== Külső Buildroot konfiguráció ellenőrzése ==="
grep -E '^(BR2_PACKAGE_(HANGD|TINYALSA_CUSTOM|MINIMP3|MBEDTLS|MOSQUITTO))=' "$OUT_DIR/.config" || true

for package in tinyalsa-custom minimp3 hangd; do
  echo
  echo "=== Buildroot package: $package ==="
  make -C "$BR2_SOURCE_DIR" O="$OUT_DIR" \
    BR2_EXTERNAL="$BR2_EXTERNAL" "$package"
done

echo
echo "Sikeres csomagfordítások. Output: $OUT_DIR"
echo "A teljes firmware és a hardveres működés ettől még nincs tesztelve."
