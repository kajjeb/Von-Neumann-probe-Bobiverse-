#!/usr/bin/env bash
# Opens a board's serial monitor and logs it to a fixed place.   Usage: tools/monitor.sh <ID>
# Logs: ~/dev/Bobiverse-logs/<ID>/ (file name set by PlatformIO). Boards come from tools/boards.sh.
set -eu
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=boards.sh
. "$here/boards.sh"

if [ -z "${1:-}" ] || ! board_lookup "$1"; then
  echo "unknown board '${1:-}'"; board_usage; exit 1
fi
port="$(board_port)"
if [ ! -e "$port" ]; then
  echo "port missing: $port"
  echo "Board unplugged? Check: ls /dev/serial/by-id/"
  exit 1
fi
pio="$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")"
dir="$HOME/dev/Bobiverse-logs/$BOARD_ID"
mkdir -p "$dir"
cd "$dir"   # log2file writes in the current folder
echo "Logging $BOARD_ID to $dir"
exec "$pio" device monitor -p "$port" -b 115200 -f time -f log2file
