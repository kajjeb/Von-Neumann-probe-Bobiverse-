# Board table shared by tools/flash.sh and tools/monitor.sh (sourced, not run).
# One line per board: ID  MAC  DEFAULT_ENV  ROLE
# ID = last 4 hex digits of the MAC, printed on the board's label. A new board = one new line.
# The MAC gives the Deck's fixed port name, so it survives replugging (ttyACMx numbers do not).
BOARDS="
6374 8C:45:98:0D:63:74 probe SuperMini, first probe node
ADAC DC:0A:69:4D:AD:AC gateway N16R8, BobNet the gateway (port marked USB)
"

# board_lookup ID -> sets BOARD_MAC, BOARD_ENV; returns 1 if unknown. Case does not matter.
board_lookup() {
  local want id mac env
  want=$(printf '%s' "$1" | tr '[:lower:]' '[:upper:]')
  while read -r id mac env _; do
    [ -n "$id" ] || continue
    if [ "$id" = "$want" ]; then BOARD_ID=$id; BOARD_MAC=$mac; BOARD_ENV=$env; return 0; fi
  done <<EOT
$BOARDS
EOT
  return 1
}

board_port() {
  echo "/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_${BOARD_MAC}-if00"
}

board_usage() {
  echo "known boards:"
  printf '%s\n' "$BOARDS" | while read -r id mac env role; do
    [ -n "$id" ] && echo "  $id  (default env $env)  $role"
  done
}
