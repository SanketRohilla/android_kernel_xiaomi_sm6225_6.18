# CronoXRemix Kernel — Linux 6.18.67 LTS for SM6225 (`tapas` / `topaz`)

[![Kernel](https://img.shields.io/badge/Linux-6.18.67%20LTS-blue.svg)](https://github.com/SanketRohilla/android_kernel_xiaomi_sm6225_6.18/releases/latest)
[![LTO](https://img.shields.io/badge/Clang%20LTO-Full-brightgreen.svg)](.github/workflows/build-tapas-618-lto.yml)
[![Device](https://img.shields.io/badge/Target-tapas%20%2F%20topaz%20(SM6225)-orange.svg)](#supported-devices--roms)
[![Release](https://img.shields.io/github/v/release/SanketRohilla/android_kernel_xiaomi_sm6225_6.18?sort=date&label=Release)](https://github.com/SanketRohilla/android_kernel_xiaomi_sm6225_6.18/releases/latest)

Universal **Android 17 ACK (`6.18.67` LTS)** kernel built with **Full Clang LTO** for **Xiaomi Redmi Note 12 4G / NFC (`tapas` / `topaz`, Snapdragon 685 / SM6225-AD)**, packaged as a self-contained **Universal AnyKernel3** flashable ZIP (`boot`, Stage-1 `vendor_boot`, Stage-2 `vendor_dlkm`, and automatic `vbmeta` patching).

---

## Downloads

Grab the latest release from [GitHub Releases](https://github.com/SanketRohilla/android_kernel_xiaomi_sm6225_6.18/releases/latest):

| Variant | Target & Features |
|---|---|
| `AnyKernel3-6.18.67-tapas-topaz-ColorOS-BakaSU-SUSFS-FullLTO.zip` | **ColorOS 16** hybrid-vendor builds — **BakaSU + SUSFS `v2.3.0`** + Full Clang LTO |
| `AnyKernel3-6.18.67-tapas-topaz-BakaSU-SUSFS-FullLTO.zip` | **AOSP / HyperOS / MIUI** — **BakaSU + SUSFS `v2.3.0`** + Full Clang LTO |
| `AnyKernel3-6.18.67-tapas-topaz-NoKSU-FullLTO.zip` | **AOSP / HyperOS / MIUI** — **Non-root (`NoKSU`)** + Full Clang LTO |

> **Recommended Recovery:** [OrangeFox 14.1 (`tapas` / `6.18.67`, `v1.2+`)](https://github.com/SanketRohilla/orangefox_device_xiaomi_tapas_618/releases/latest) — includes both FocalTech and Goodix GT9896 touch modules (flashable `.zip` and Fastboot `.img`).

---

## Supported Devices & ROMs

- **Devices:** Xiaomi Redmi Note 12 4G (`tapas`) and Redmi Note 12 4G NFC (`topaz`) — `SM6225-AD` / `khaje`
- **ROM Compatibility (Android 13 – 17+, Enforcing & Permissive):** Tested across AOSP (crDroid 17), HyperOS (HyperOS 2/3/4), MIUI 14, RealmeUI, ColorOS 16, OxygenOS, OneUI, OriginOS, and MyUI.
- **Cross-ROM Fixes Built In:**
  - Accepts legacy Android 13–15 HW-wrapped `fscrypt` provisioning keys
  - SELinux compatibility for legacy vendor policies (`firmware_load`, `io_uring`, `watch_mountns`)
  - Clean `LOCALVERSION` for Android 13–17+ `libvintf` compatibility
  - Native `lz4_legacy` `vendor_boot` packing & `vbmeta` flag handling in AnyKernel3

---

## Key Features

- **Full Hardware Bring-Up:** `120 Hz` display (`60/90/120 Hz`), FocalTech (`fts_ts`) & Goodix GT9896 (`goodix_ts_9896`) touch + DT2W, Adreno GPU (`msm_kgsl` with 6.18 cache fix), Wi-Fi + BT, NFC (`st21nfc` / `stm_nfc_i2c`), 7 cameras + torch (`leds_qti_flash`), Goodix & FPC fingerprint, `wcd937x` + `aw87xxx` SmartPA audio, all sensors (`bmi3x0`, `mmc56x3x`, `tmd2755`), `s2idle` deep sleep
- **Thermals & Memory Scaling:** Full `tsens24xx`, `adc-tm5`, `pm6125-tz`, and `mi_thermal_interface` support (`25` thermal zones) + `memlat` DDR frequency scaling (`qcom_scmi_client` DT fallback)
- **Responsiveness & Tuning:** `schedutilmium` governor with `NEXT_BUDDY`, tuned `PELT` multiplier (`2`), touch-triggered Gold boost + `kgsl` boost, `sm6225` 3-tier Flash I/O scheduler, `MGLRU`, `BBR` + `FQ`, `NTSYNC`
- **Security:** `Baseband-Guard` (protects baseband/IMEI/EFS partitions from unauthorized block writes), SELinux `Enforcing` ready, optional **BakaSU + SUSFS `v2.3.0`**

---

## How to Flash

1. Boot into **[OrangeFox 14.1 (`6.18.67`, `v1.2+`)](https://github.com/SanketRohilla/orangefox_device_xiaomi_tapas_618/releases/latest)** recovery.
2. Flash the matching AnyKernel3 `.zip` for your ROM (`ColorOS-BakaSU-SUSFS`, `BakaSU-SUSFS`, or `NoKSU`). AnyKernel3 automatically flashes `boot`, Stage-1 `vendor_boot`, `vendor_dlkm`, and `vbmeta`.
3. Reboot to system.

### Common Issues & Solutions
- **Touch stopped working in recovery after flashing a `5.15` ROM:** On `tapas`/`topaz`, Header v4 recovery boots the kernel from `boot_<slot>` and loads matching modules from recovery/`vendor_boot`. Flashing a `5.15` ROM overwrites `boot` and causes a `vermagic` mismatch. **Solution:** Stay in recovery (or use `adb shell twrp install`) and flash **OrangeFox 14.1 (`6.18.67`) + AnyKernel3** in the same session before rebooting.
- **`Error 7 (kInstallDeviceOpenError)` when flashing A/B `payload.bin` ROMs (crDroid / EvolutionX):** Caused by either an oversized inactive slot filling `super` or an older recovery wiping `/metadata/ota/snapshots`. **Solution:** Shrink unused logical partitions in `fastbootd` (`fastboot resize-logical-partition <old_slot_part> 0`) and use **OrangeFox 14.1 (`v1.0+`)**.
- **Key Attestation app still shows "Bootloader Unlocked" with SUSFS:** SUSFS hides root and spoofs `ro.boot.verifiedbootstate=green`, while Key Attestation validates hardware-signed TEE/KeyMint certificates. **Solution:** Install `susfs4ksu` + `TrickyStore` (with valid keybox) + `ZygiskNext`/`ReZygisk` in KSU modules.

---

## Repository Layout

```text
.
├── .github/workflows/       # Full Clang LTO CI (build-tapas-618-lto.yml) & compile gates
├── common/                  # Android 17 ACK 6.18.67 LTS tree (sched, fscrypt, SUSFS, Baseband-Guard, MGLRU)
├── soc/                     # SM6225 / khaje SoC, clocks, tsens24xx, adc-tm5, memlat, mi_thermal
├── qcom-modules/            # Display, KGSL, Audio, Camera, Video, WLAN, BT, RMNet, SecureMSM
├── vendor/                  # tapas-extra (Goodix/FPC, NFC, vibrator, ashmem) & adsprpc-515
├── BakaSU/                  # KernelSU + SUSFS v2.3.0 integration
├── ci/                      # AnyKernel3 template, build assets & CI packaging scripts
└── scripts/                 # Module ELF checks (check_modules.py) & helper scripts
```

---

## Building via GitHub Actions

Trigger **[Build 6.18.67 tapas/topaz Kernel (Full Clang LTO)](.github/workflows/build-tapas-618-lto.yml)** via `workflow_dispatch`:
- `variant`: choose `bakasu`, `noksu`, `cos`, or multi-variant modes defined in the workflow
- `lto_mode`: `full` | `thin`
- `localversion`: e.g. `-cronoxremix-v1.0.6`

---

## Credits & References

- **Android Common Kernel (ACK):** AOSP `kernel/common` (`android17-6.18`)
- **Upstream SM6225 6.18 Base:** [zaneeeene/android_kernel_618_for_sm6225](https://github.com/zaneeeene/android_kernel_618_for_sm6225)
- **Qualcomm & Xiaomi Sources:** MiCode (`Xiaomi_Kernel_OpenSource`), OPlus SM6225, CLO / OnePlusOSS
- **Root, Security & Packaging:** KernelSU / BakaSU, SUSFS (`v2.3.0`), Baseband-Guard, [osm0sis/AnyKernel3](https://github.com/osm0sis/AnyKernel3)
