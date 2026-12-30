#!/bin/bash
set -u
ROOT=${TEST_ROOT:-}
NAME=bc250-iommu-gpu-passthrough
BIN=/usr/local/bin/$NAME
UNIT=/etc/systemd/system/$NAME.service
BLOCK=/etc/modprobe.d/$NAME.conf
fail() { echo "FAILED: $1"; exit 1; }
gpu() {
  local d
  for d in "$ROOT"/sys/bus/pci/devices/*; do
    [ "$(cat "$d/vendor" 2>/dev/null)" = 0x1002 ] && [ "$(cat "$d/device" 2>/dev/null)" = 0x13fe ] && { echo "$d"; return; }
  done
}
other_blocks() {
  grep -lsE '^[[:space:]]*blacklist[[:space:]]+amdgpu' "$ROOT"/etc/modprobe.d/*.conf | grep -vxF "$ROOT$BLOCK"
}
initramfs() {
  if [ -n "$ROOT" ]; then echo "initramfs not rebuilt (test in $ROOT)"; return 0; fi
  if command -v limine-mkinitcpio >/dev/null; then limine-mkinitcpio
  elif command -v mkinitcpio >/dev/null; then mkinitcpio -P
  elif command -v dracut >/dev/null; then dracut --regenerate-all --force
  elif command -v update-initramfs >/dev/null; then update-initramfs -u -k all
  else return 1; fi
}
unit() {
  if [ -n "$ROOT" ]; then systemctl --root="$ROOT" "$1" "$NAME.service"
  else systemctl daemon-reload && systemctl "$1" "$NAME.service"; fi
}
show_status() {
  local d g
  d=$(gpu)
  [ -n "$d" ] || fail "BC-250 GPU not found"
  g=$(readlink -f "$d/iommu_group" 2>/dev/null)
  if [ -z "$g" ] || [ ! -e "$g/type" ]; then echo "IOMMU: off"
  else echo "IOMMU: on"; echo "GPU: group $(basename "$g") in $(cat "$g/type")"; fi
  [ -e "$d/driver" ] && echo "GPU driver: $(basename "$(readlink -f "$d/driver")")" || echo "GPU driver: none"
  if [ -e "$ROOT$BIN" ] && [ -e "$ROOT$UNIT" ]; then echo "fix: installed"; else echo "fix: not installed"; fi
}
install_fix() {
  local conf
  [ -n "$(gpu)" ] || fail "BC-250 GPU not found; nothing was changed"
  conf=$(cat "$ROOT"/etc/mkinitcpio.conf "$ROOT"/etc/mkinitcpio.conf.d/*.conf 2>/dev/null | grep -vE '^[[:space:]]*#')
  if grep -qE '^[[:space:]]*MODULES\+?=.*amdgpu' <<< "$conf"; then fail "remove amdgpu from MODULES in mkinitcpio.conf; nothing was changed"; fi
  if grep -qE '^[[:space:]]*HOOKS\+?=.*\bkms\b' <<< "$conf" && ! grep -qE '^[[:space:]]*HOOKS\+?=.*\bmodconf\b' <<< "$conf"; then fail "mkinitcpio.conf uses kms without modconf; nothing was changed"; fi
  install -d "$ROOT/usr/local/bin" "$ROOT/etc/systemd/system" "$ROOT/etc/modprobe.d" || fail "creating the folders"
  cat > "$ROOT$BIN" <<'F' || fail "writing $BIN"
#!/bin/bash
set -u
for d in /sys/bus/pci/devices/*; do
  [ "$(cat "$d/vendor" 2>/dev/null)" = 0x1002 ] && [ "$(cat "$d/device" 2>/dev/null)" = 0x13fe ] || continue
  t=$(readlink -f "$d/iommu_group" 2>/dev/null)/type
  [ -w "$t" ] || continue
  [ "$(cat "$t")" = identity ] || echo identity > "$t"
  echo "GPU $(basename "$d"): $(cat "$t")"
done
exec modprobe amdgpu
F
  chmod 755 "$ROOT$BIN" || fail "setting permissions on $BIN"
  cat > "$ROOT$UNIT" <<F || fail "writing $UNIT"
[Unit]
Description=IOMMU identity mode for the BC-250 GPU
DefaultDependencies=no
Before=sysinit.target shutdown.target
Conflicts=shutdown.target

[Service]
Type=oneshot
RemainAfterExit=yes
ExecStart=$BIN

[Install]
WantedBy=sysinit.target
F
  unit enable || fail "enabling the service"
  echo "blacklist amdgpu" > "$ROOT$BLOCK" || fail "writing $BLOCK"
  if ! initramfs; then
    rm -f "$ROOT$BLOCK"
    fail "rebuilding the initramfs; the amdgpu block was removed. Fix the error and install again before restarting"
  fi
  echo "OK. Enable the IOMMU in the BIOS: AMD CBS > NB Configuration > IOMMU: Enabled."
}
remove_fix() {
  local o
  o=$(other_blocks)
  [ -z "$o" ] || fail "amdgpu is also blocked in $o; without the service the screen would stay black. Nothing was changed"
  if [ -e "$(readlink -f "$(gpu)/iommu_group" 2>/dev/null)/type" ] && ! grep -qE '(^| )(iommu=pt|iommu.passthrough=1)( |$)' "$ROOT/proc/cmdline"; then
    fail "the IOMMU is on; disable it in the BIOS before removing the fix, or the screen will stay black. Nothing was changed"
  fi
  rm -f "$ROOT$BLOCK" || fail "removing $BLOCK"
  initramfs || fail "rebuilding the initramfs; the service was kept"
  [ ! -e "$ROOT$UNIT" ] || unit disable || fail "disabling the service"
  rm -f "$ROOT$UNIT" "$ROOT$BIN" || fail "removing the files"
  echo "OK. Fix removed."
}
case ${1:-} in
  status) show_status ;;
  install|remove)
    [ "$EUID" = 0 ] || [ -n "$ROOT" ] || { echo "run with sudo"; exit 1; }
    "$1_fix" ;;
  *) echo "usage: sudo $0 status | install | remove"; exit 1 ;;
esac
