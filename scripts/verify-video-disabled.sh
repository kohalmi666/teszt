#!/usr/bin/env bash
set -euo pipefail

SDK_DIR="${1:-}"
if [[ -z "$SDK_DIR" || ! -d "$SDK_DIR" ]]; then
  echo "Usage: $0 /path/to/luckfox-pico-sdk" >&2
  exit 2
fi

MEDIA_OUT="$SDK_DIR/output/out/media_out"
APP_OUT="$SDK_DIR/output/out/app_out"
BOARD_DIR="$SDK_DIR/project/cfg/BoardConfig_IPC"
OVERLAY_DIR="$BOARD_DIR/overlay/overlay-luckfox-video-disabled"
BOARD_CONFIG="$BOARD_DIR/BoardConfig-SPI_NAND-Buildroot-RV1103_Luckfox_Pico_Plus-IPC.mk"

grep -qx 'export RK_DISABLE_VIDEO_STACK=y' "$BOARD_CONFIG" || {
  echo "Video-disable board flag missing from staged board config." >&2
  exit 1
}
test -s "$OVERLAY_DIR/etc/dhcpcd.conf"
test -x "$OVERLAY_DIR/etc/init.d/S30ethmac"

if [[ -d "$MEDIA_OUT" ]] && find "$MEDIA_OUT" -type f -print -quit | grep -q .; then
  echo "Vendor media output is not empty although video stack is disabled:" >&2
  find "$MEDIA_OUT" -maxdepth 3 -type f | head -50 >&2
  exit 1
fi

if [[ -d "$APP_OUT" ]]; then
  forbidden="$(find "$APP_OUT" -type f \(
    -name rkipc -o
    -name RkLunch.sh -o
    -name RkLunch-stop.sh -o
    -name 'librockchip_mpp.so*' -o
    -name 'librkaiq.so*' -o
    -name 'librockit*.so*'
  \) -print -quit)"
  if [[ -n "$forbidden" ]]; then
    echo "Video application/media artifact remains in app output: $forbidden" >&2
    exit 1
  fi
fi

echo "Vendor video userspace check passed."
echo "Kernel camera modules and rk_dma_heap_cma are intentionally outside this first phase."
