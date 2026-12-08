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

cd "$SDK_DIR"
exec ./build.sh all
