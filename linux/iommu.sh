#!/bin/bash
set -u
ROOT=${TEST_ROOT:-}
NAME=bc250-iommu-gpu-passthrough
BIN=/usr/local/bin/$NAME
UNIT=/etc/systemd/system/$NAME.service
BLOCK=/etc/modprobe.d/$NAME.conf
MARK=/etc/$NAME.kargs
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
  if [ -n "$ROOT" ]; then echo "initramfs not rebuilt (test in $ROOT)"; return "${TEST_INITRAMFS:-0}"; fi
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
atomic() { [ -e "$ROOT/run/ostree-booted" ]; }
iommu_on() { [ -e "$(readlink -f "$(gpu)/iommu_group" 2>/dev/null)/type" ]; }
has_pt() { grep -qE '(^| )(iommu=pt|iommu.passthrough=1)( |$)'; }
drop_service() {
  [ ! -e "$ROOT$UNIT" ] || unit disable || return 1
  rm -f "$ROOT$UNIT" "$ROOT$BIN"
}
fedora() { [ -e "$ROOT/etc/fedora-release" ] && command -v grubby >/dev/null; }
kargs() {
  if atomic; then
    case $1 in
      show) rpm-ostree kargs ;;
      add) rpm-ostree kargs --append-if-missing=iommu=pt ;;
      delete) rpm-ostree kargs --delete-if-present=iommu=pt ;;
    esac
  else
    case $1 in
      show) grubby --info=ALL | sed -n 's/^args="\(.*\)"$/\1/p' ;;
      add) grubby --update-kernel=ALL --args=iommu=pt ;;
      delete) grubby --update-kernel=ALL --remove-args=iommu=pt ;;
    esac
  fi
}
all_pt() {
  local line n=0
  while read -r line; do
    [ -n "$line" ] || continue
    has_pt <<< "$line" || return 1
    n=1
  done
  [ "$n" = 1 ]
}
install_kargs() {
  local args
  ! atomic || command -v rpm-ostree >/dev/null || fail "this system is image-based but has no rpm-ostree; nothing was changed"
  args=$(kargs show) && [ -n "$args" ] || fail "reading the kernel arguments; nothing was changed"
  if ! all_pt <<< "$args"; then
    if grep -oE '(^| )iommu(\.passthrough)?=[^ ]*' <<< "$args" | grep -qvE 'iommu=pt$|iommu.passthrough=1$'; then fail "another iommu argument is already set; remove it first. Nothing was changed"; fi
    kargs add || { kargs delete; fail "adding iommu=pt; leave the IOMMU off"; }
    kargs show | all_pt || { kargs delete; fail "iommu=pt was not added; leave the IOMMU off"; }
    touch "$ROOT$MARK" || fail "writing $MARK"
  fi
  rm -f "$ROOT$BLOCK" && drop_service || fail "removing the files of the other method"
  echo "OK. Restart with the IOMMU still off and run: $0 status"
  echo "Enable the IOMMU in the BIOS only if it shows \"iommu=pt: active\"."
}
remove_kargs() {
  if iommu_on; then fail "the IOMMU is on; disable it in the BIOS before removing the fix, or the screen will stay black. Nothing was changed"; fi
  rm -f "$ROOT$BLOCK" && drop_service || fail "removing the service"
  if [ -e "$ROOT$MARK" ]; then
    kargs delete || fail "removing iommu=pt"
    rm -f "$ROOT$MARK"
  fi
  echo "OK. Fix removed. Restart to apply."
}
show_status() {
  local d g
  d=$(gpu)
  [ -n "$d" ] || fail "BC-250 GPU not found"
  g=$(readlink -f "$d/iommu_group" 2>/dev/null)
  if [ -z "$g" ] || [ ! -e "$g/type" ]; then echo "IOMMU: off"
  else echo "IOMMU: on"; echo "GPU: group $(basename "$g") in $(cat "$g/type")"; fi
  [ -e "$d/driver" ] && echo "GPU driver: $(basename "$(readlink -f "$d/driver")")" || echo "GPU driver: none"
  if has_pt < "$ROOT/proc/cmdline"; then echo "iommu=pt: active"
  elif [ -e "$ROOT$MARK" ]; then echo "iommu=pt: waiting for a restart"
  elif [ -e "$ROOT$BIN" ] && [ -e "$ROOT$UNIT" ] && [ -e "$ROOT$BLOCK" ]; then echo "fix: installed"
  else echo "fix: not installed"; fi
}
install_fix() {
  local conf had=
  [ -n "$(gpu)" ] || fail "BC-250 GPU not found; nothing was changed"
  if atomic || fedora; then install_kargs; return; fi
  conf=$(cat "$ROOT"/etc/mkinitcpio.conf "$ROOT"/etc/mkinitcpio.conf.d/*.conf 2>/dev/null | grep -vE '^[[:space:]]*#')
  if grep -qE '^[[:space:]]*MODULES\+?=.*amdgpu' <<< "$conf"; then fail "remove amdgpu from MODULES in mkinitcpio.conf; nothing was changed"; fi
  if grep -qE '^[[:space:]]*HOOKS\+?=.*\bkms\b' <<< "$conf" && ! grep -qE '^[[:space:]]*HOOKS\+?=.*\bmodconf\b' <<< "$conf"; then fail "mkinitcpio.conf uses kms without modconf; nothing was changed"; fi
  [ -e "$ROOT$BIN" ] && [ -e "$ROOT$UNIT" ] && [ -e "$ROOT$BLOCK" ] && had=1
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
    [ -z "$had" ] || fail "rebuilding the initramfs; the fix that was already installed was kept"
    rm -f "$ROOT$BLOCK"
    drop_service || fail "rebuilding the initramfs; the amdgpu block was removed, but the service was not. Leave the IOMMU off"
    fail "rebuilding the initramfs; everything was undone. Leave the IOMMU off until the install ends with OK"
  fi
  echo "OK. Enable the IOMMU in the BIOS: AMD CBS > NB Configuration > IOMMU: Enabled."
}
remove_fix() {
  local o
  if atomic || fedora; then remove_kargs; return; fi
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
