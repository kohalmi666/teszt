#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SDK_DIR="${SDK_DIR:-${ROOT_DIR}/work/luckfox-pico}"
BR2_DIR="${BR2_DIR:-${SDK_DIR}/sysdrv/source/buildroot/buildroot-2023.02.6}"
TARGET_DIR="${TARGET_DIR:-${BR2_DIR}/output/target}"
OUT_DIR="${1:-${ROOT_DIR}/build/external-bin}"

if [[ ! -d "$TARGET_DIR" ]]; then
  echo "HIBA: nem található a Buildroot target rootfs: $TARGET_DIR" >&2
  echo "Előbb futtasd a firmware buildet." >&2
  exit 1
fi

declare -A BINARIES=(
  [hangd]="usr/bin/hangd"
  [mosquitto]="usr/sbin/mosquitto"
  [mosquitto_pub]="usr/bin/mosquitto_pub"
  [mosquitto_sub]="usr/bin/mosquitto_sub"
  [tinyplay]="usr/bin/tinyplay"
  [tinymix]="usr/bin/tinymix"
  [tinypcminfo]="usr/bin/tinypcminfo"
)

for name in "${!BINARIES[@]}"; do
  src="$TARGET_DIR/${BINARIES[$name]}"
  if [[ ! -x "$src" ]]; then
    echo "HIBA: hiányzó vagy nem futtatható build eredmény: $src" >&2
    exit 1
  fi
done

mkdir -p "$OUT_DIR"
for name in "${!BINARIES[@]}"; do
  install -m 0755 "$TARGET_DIR/${BINARIES[$name]}" "$OUT_DIR/$name"
done

cat > "$OUT_DIR/VERZIOK.txt" <<'VERSIONS'
Build source: Luckfox Pico Plus Buildroot
Buildroot: 2023.02.6
SDK commit: 824b817f889c2cbff1d48fcdb18ab494a68f69d1
Toolchain: arm-rockchip830-linux-uclibcgnueabihf, GCC 8.3.0
hangd: 0.5.1 (external/hangd)
minimp3: 48e3a085f0e1a99446b34614e1e7f17f09dc2e82
TinyALSA: a7cd26a17fe2add2ff38d2f281ed0b919187a068
Mosquitto: Buildroot 2.0.18
Mbed TLS: Buildroot 2.28.5 (compile compatibility must be verified)
VERSIONS

echo "A hét program exportálva ide: $OUT_DIR"
