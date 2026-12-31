# BC-250: real TPM 2.0 and Secure Boot in the BIOS

Modified P3.00 BIOS for the ASRock/AMD BC-250 with:

- **TPM 2.0 (fTPM)** from the APU's own security processor, with no physical module, and boot measurements (PCRs) recorded by the BIOS;
- **Secure Boot** verified by the BIOS, with factory keys (Microsoft 2011 and 2023) and a menu to enroll your own;
- **BIOS screen** in *Security > Secure Boot*, with Standard/Custom mode and key management;
- **TPM menu** in *Advanced > AMD fTPM configuration*: shows the TPM status, turns it on or off, sets the factory reset behavior and clears the keys;
- **PSP Firmware Versions** visible in the BIOS.

Nothing is emulated: the TPM is AMD's own, and the BIOS itself checks the signatures.

> [!CAUTION]
> Flashing a BIOS can brick the board. Have a **3.3 V** SPI programmer and a copy of your BIOS before you start. Use at your own risk, with no warranty.

## What has been tested

| Test | Status |
|---|---|
| Boot, video, TPM and Secure Boot on a real BC-250 | works |
| Flashing over P3.00, keeping the settings | the resulting image is the same one running on the real board |
| `tools/flash.sh` | tested on a simulated chip; `check` also tested on a real BC-250 with the Winbond chip |
| Boards with the Macronix chip | supported by `tools/flash.sh` and tested on a simulated chip; the exact chip model of the other boards is not confirmed yet |
| Full image, with factory settings | flashed with `flashrom` on a real BC-250; the chip, read back, was identical to the full image: it booted, found the system by itself, created the TPM from scratch, PCRs checked, and Secure Boot turned on after enrolling the keys |
| *AMD fTPM configuration* menu | the screen displays correctly on a real BC-250; turning on, turning off and clearing were only tested in a virtual machine with a simulated TPM |
| IOMMU on Linux 7.4 | on a real board, kernel 7.4.0 put the GPU in `identity` by itself, without `linux/iommu.sh`: video and acceleration work |
| IOMMU with `linux/iommu.sh` | works on a second BC-250 with Bazzite, reported by its owner; on CachyOS the same method runs on a real board, but the script itself was only tested in an isolated folder; the Fedora (`grubby`) path was only simulated |
| Flashing with an external programmer | not tested yet |
| Other BC-250 units | two other owners flashed it and report it working; one of them, with a different BIOS chip and Bazzite, confirmed TPM 2.0, Secure Boot and IOMMU |

## Read before flashing

- **Extra cores:** the P3.00 used as the base already included the `Bc250CoreUnlockDxe` module, which was not made in this project. It only acts if you enable *Unlock CPU Cores* in the BIOS menu; the factory setting is *Disabled*. On some boards these cores are defective and cause crashes.
- **Secure Boot is off by default.** The components are already active, but you decide when to turn it on.
- **IOMMU:** it is off by default. On Linux 7.3 or older, it needs a fix first. Before enabling it, see [IOMMU on Linux](#iommu-on-linux), or the screen may stay black.
- **Windows with BitLocker:** suspend BitLocker before flashing.
- **Automatic fallback:** if the board fails to reach the system 6 times in a row, the BIOS goes back to the old Secure Boot components by itself. This does not protect against an interrupted flash.

## Flashing with flash.sh

`tools/flash.sh` runs on Linux, on the BC-250 itself. It writes only the new parts of the BIOS and keeps your settings, your Secure Boot keys, the TPM contents and your memory split.

| Command | What it does |
|---|---|
| `check` | reads the chip, saves a backup and says whether your BIOS is compatible; writes nothing to the chip |
| `flash` | does the same checks, asks for confirmation, writes and verifies |
| `restore` | puts back the parts saved in a backup |

### 1. Prepare

- Turn off Secure Boot in the BIOS and boot the regular kernel.
- Install `flashrom`, `python3` and `git`. On CachyOS or Arch:

  ```bash
  sudo pacman -S --needed flashrom python git
  ```

- Use a stable power supply and close other programs. Never run two `flashrom` commands at the same time: they disturb each other.
- Supported BIOS chips: Winbond W25Q128.V and Macronix MX25L12835F. The script finds out which one your board has.

### 2. Download

Clone this repository and enter its folder, or use *Code > Download ZIP* and extract it. Run the next commands from inside that folder.

Check that the BIOS file was not damaged:

```bash
(cd bios && sha256sum -c SHA256SUMS)
```

It should say `OK`, or the same word in your system's language.

### 3. Check your board

```bash
sudo tools/flash.sh check
```

It creates a backup named `bios-backup-DATE-TIME.rom` in the current folder. **Copy it to another device.**

`flashrom` may show a long warning about laptops. That warning alone is not an error.

Continue only if the last line is `Compatible. Nothing was written.` Any other message means that your BIOS is different from the P3.00 used as the base, or that something is missing. In that case, do not flash. If it says that no supported chip was found, or that reading failed, open an issue with the full output, your distribution, your kernel (`uname -r`) and your `flashrom --version`.

### 4. Flash

```bash
sudo tools/flash.sh flash
```

1. It reads the chip again and saves a new backup.
2. When it asks, type `FLASH` in capital letters and press Enter. Anything else cancels.
3. Wait. It writes and verifies four parts: `trustlet`, `directory`, `modules` and `startup`. **Do not power off, restart or suspend the board.**
4. When it ends with `OK. Shut down completely and power on again.`, do exactly that. A simple restart is not enough.

If `FAILED` appears after the writing has started, **do not power off and do not restart**. Run the `restore` command that it shows.

### 5. First boot

In the BIOS, open *Advanced > AMD fTPM configuration*. It should show *TPM 2.0 Device Found*. On Linux, this command should print `2`:

```bash
cat /sys/class/tpm/tpm0/tpm_version_major
```

### Going back to the previous BIOS

Use the backup made before flashing, with its real name:

```bash
sudo tools/flash.sh restore bios-backup-YYYY-MM-DD-HHMMSS.rom
```

It restores the same four parts and keeps your current settings. If the board does not power on, only an external programmer can recover it.

### With an external programmer

Chip: Winbond W25Q128 or Macronix MX25L12835F, 16 MB, 3.3 V. The board also has a smaller 512 KB chip: do not write to it. Read the chip twice and keep the copy. Write the whole `bios/bc250-ftpm-secureboot.rom`. All settings go back to factory defaults, including the memory split: on the tested board, 8 GB went to video.

## Turning on Secure Boot

These are the steps, in the order used on the real board with Limine.

1. On Linux, create your keys and send them to the BIOS. `-m` keeps Microsoft's keys:

   ```bash
   sudo sbctl create-keys
   ```

   ```bash
   sudo sbctl enroll-keys -m
   ```

   If `sbctl` complains that a file is immutable, use `sudo chattr -i` on the file it names. If it asks for *Setup Mode*, choose *Custom* and *Reset To Setup Mode* in the BIOS.
2. Sign the boot loader and the kernel with `sbctl sign -s`.
3. In the BIOS, open *Security > Secure Boot*, set it to *Enabled* and save with F10.
4. Check with `sbctl status`.

You can also enroll from the BIOS, without commands: *Secure Boot Mode: Custom > Key Management*, which accepts `.cer`, `.der`, `.pem`, `.esl` and `.auth` files from a FAT disk, or *Enroll Efi Image* to authorize a specific file.

## TPM menu

In *Advanced > AMD fTPM configuration*:

| Option | What it does |
|---|---|
| *AMD fTPM switch* | turns the TPM on or off from the next boot |
| *Erase fTPM NV for factory reset* | if the TPM data stored on the chip belongs to another processor, allows it to be recreated |
| *TPM Clear* | immediately erases the keys stored in the TPM; data encrypted with them becomes inaccessible |

*TPM Clear* does not work if the system has set a lockout password on the TPM; in that case the BIOS tells you and nothing is erased.

## IOMMU on Linux

The BC-250 GPU gives no video when the IOMMU translates its memory accesses. The GPU has to stay in passthrough (`identity`), while the IOMMU remains active for the rest of the system. Check your kernel version with `uname -r`:

| Kernel | What to do |
|---|---|
| 7.4 or newer | Linux does this by itself for AMD integrated GPUs, so the script is not needed |
| 7.3 or older, including LTS kernels | install `linux/iommu.sh` before enabling the IOMMU |

### Linux 7.4 or newer

Enable *AMD CBS > NB Configuration > IOMMU: Enabled* in the BIOS and start Linux. This command should show the GPU group in `identity`:

```bash
linux/iommu.sh status
```

`fix: not installed` is normal here. On the tested board, with kernel 7.4.0, Linux put only the GPU in `identity` without the script, and video and acceleration worked. If the screen stays black, set the IOMMU back to *Disabled* in the BIOS.

- If you also keep an older kernel in the boot menu, install the script: that kernel still needs it when the IOMMU is on.
- If the script is already installed, you can keep it. It finds the GPU group already in `identity` and only loads `amdgpu`.
- Check your NVMe SSD as well: see [NVMe SSD errors on Linux 7.4](#nvme-ssd-errors-on-linux-74).

### NVMe SSD errors on Linux 7.4

With the IOMMU on, Linux 7.4 has a [bug with several NVMe SSD models](https://github.com/CachyOS/linux-cachyos/issues/1263): the SSD tries to read memory outside its area and the IOMMU blocks it. One owner of another computer reported corrupted files. It is not caused by this BIOS or by the BC-250.

1. Use the computer normally for a few hours, because the errors can take a while to appear, and check:

   ```bash
   sudo dmesg | grep IO_PAGE_FAULT
   ```

   If there are no lines with `nvme`, nothing needs to be done.
2. If there are, update the kernel, restart and check again. Newer kernels include the fix for more SSD models.
3. If the errors continue, find the ID of your SSD, shown in the last pair of square brackets, such as `[2646:5017]`:

   ```bash
   lspci -nn | grep -i "non-volatile"
   ```

4. Turn on the fix with the command for your system. Replace `2646:5017` with the ID of your SSD.

   **Bazzite and similar systems:**

   ```bash
   sudo rpm-ostree kargs --append-if-missing="nvme.quirks=2646:5017:dmapool_align_512"
   systemctl reboot
   ```

   To undo it:

   ```bash
   sudo rpm-ostree kargs --delete-if-present="nvme.quirks=2646:5017:dmapool_align_512"
   systemctl reboot
   ```

   **Fedora:**

   ```bash
   sudo grubby --update-kernel=ALL --args="nvme.quirks=2646:5017:dmapool_align_512"
   systemctl reboot
   ```

   To undo it:

   ```bash
   sudo grubby --update-kernel=ALL --remove-args="nvme.quirks=2646:5017:dmapool_align_512"
   systemctl reboot
   ```

   **CachyOS with Limine:** add this line to `/etc/default/limine`:

   ```text
   KERNEL_CMDLINE[default]+=" nvme.quirks=2646:5017:dmapool_align_512"
   ```

   Then run:

   ```bash
   sudo limine-mkinitcpio
   systemctl reboot
   ```

   To undo it, delete the line and run the same commands.

   If Linux does not start after this, choose the previous entry in the boot menu, or remove the argument there.
5. Check that the fix is active. This should show `dmapool_align_512`, and the command in step 1 should no longer show lines with `nvme`:

   ```bash
   cat /sys/class/nvme/nvme*/quirks
   ```

If there were errors and your system uses Btrfs, `sudo btrfs scrub start -r /` looks for corrupted files without changing anything, and `sudo btrfs scrub status /` shows the result.

### Linux 7.3 or older

The script puts only the GPU in `identity`. It needs `systemd`.

1. With the IOMMU still off, install the fix:

   ```bash
   sudo linux/iommu.sh install
   ```

   Continue only if it shows `OK`. If it shows `FAILED`, leave the IOMMU off and fix the problem it reports.

   On Fedora, Bazzite and similar systems, restart once with the IOMMU still off and continue only if `linux/iommu.sh status` shows `fix: active`.
2. Restart and enable *AMD CBS > NB Configuration > IOMMU: Enabled* in the BIOS. The duplicate option in *CPU Configuration* was removed because it did not enable the IOMMU on the tested board.
3. Check the result:

   ```bash
   linux/iommu.sh status
   ```

   It should show `IOMMU: on` and the GPU group in `identity`.

If the screen stays black, set the IOMMU back to *Disabled* in the BIOS.

To remove the fix, disable the IOMMU in the BIOS first, and then run:

```bash
sudo linux/iommu.sh remove
```

What it does: a service puts the GPU's IOMMU group in `identity` early in the boot and only then loads `amdgpu`, which is blocked until that point. The script also rebuilds the initramfs; it supports `limine-mkinitcpio`, `mkinitcpio`, `dracut` and `update-initramfs`, but only CachyOS with Limine was used on a real board.

On Fedora (`grubby`) and image-based systems (`rpm-ostree`), such as Bazzite, the initramfs is not rebuilt: the `modprobe.blacklist=amdgpu` kernel argument holds `amdgpu` back until the service runs. It works on a real board with Bazzite; the Fedora (`grubby`) path was only tested in a simulated system.

On these systems:

- Do not remove `modprobe.blacklist=amdgpu` while the IOMMU is on: the screen will stay black.
- If there is no video even with the IOMMU off, choose the previous entry in the boot menu, or press `e` there and delete `modprobe.blacklist=amdgpu`.
- `remove` may ask for a restart and a second run before it deletes the service.
- An earlier version of this script used `iommu=pt`. Running `install` again replaces it.

## Building from source

```bash
src/build.sh BC250-P3.00.rom AMD4700S-C0A.rom
```

Requires your board's P3.00, without this modification, and the AMD 4700S C0A BIOS. At the end it compares the result with the published image and should say `identical to the published image`. The result only matches if your P3.00 is the same as the one used as the base.

| Folder | Contents |
|---|---|
| `bios/` | ready-made image and its SHA-256 |
| `tools/` | flashing and image tools |
| `src/bios` | build stages |
| `src/efi`, `src/tcg` | TPM and boot measurements |
| `src/sb` | Secure Boot, menu and factory keys |
| `linux/` | IOMMU fix for the GPU, for Linux 7.3 or older |

The stages are 1, 2, 4, 6, 8 and 11; the others were tests. The `.efi` files are already compiled. To recompile them, run `make -B` in `src/efi`, `src/tcg` or `src/sb`; it uses `clang` and `lld`. Five of the files used in the image change only in the timestamp. `ftpm-module-flashed.efi` is an earlier revision of `ftpm-module.c`; it stays inactive in the final version, where the TPM is provided by the components in `src/tcg`.

A few internal module names inside the image are in Portuguese, such as `ChavePei` (gate), `MedeDxe` (measure), `TabelaDxe` (table) and `PadraoDxe` (defaults). They were kept because changing them would produce a different, untested image.

## Rights

The image and the `parts` folders contain AMI and AMD code (BC-250 and 4700S BIOS), which belongs to its owners. This project is not affiliated with AMD, ASRock or AMI.
