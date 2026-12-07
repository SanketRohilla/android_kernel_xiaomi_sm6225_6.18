# Linux 6.18.67 LTS (`tapas` / `topaz`) Stable Checkpoint — `v6.18.67-universal-stable`

## Checkpoint Metadata
- **Tag:** `v6.18.67-universal-stable`
- **Verified Kernel/CI Commit:** `765555889d6224838eb759d60971bf3eab36c105`
- **GitHub Actions Run:** [`47890848383`](https://github.com/SanketRohilla/android_kernel_xiaomi_sm6225_6.18/actions/runs/47890848383) (`Build 6.18.67 tapas/topaz Kernel (Full Clang LTO)`)
- **Kernel Release:** `6.18.67-android17-8-g765555889d62` (`root@sanketrohilla`, `#1 SMP PREEMPT Mon Dec 7 18:58:42 UTC 2026 aarch64`)
- **Toolchain:** AOSP Clang `r584948c` (Clang 22.0.1 + LLD 22.0.1), Full Clang LTO (`CONFIG_LTO_CLANG_FULL=y`), `-O2`
- **Target Devices:** Xiaomi Redmi Note 12 4G (`tapas`) & NFC (`topaz`), SM6225 / Khaje
- **Verified Artifact SHA-256:**
  - `AnyKernel3-6.18.67-tapas-topaz-BakaSU-FullLTO.zip`: `f5c26fb96630760d7e3496c8d30bd4fee9dbac4c1830370abacf19c12858fa7e`
  - `AnyKernel3-6.18.67-tapas-topaz-NoKSU-FullLTO.zip`: `a7bbd4f92875690664e4c2f86436747a13cd7bf1c81b55570afe73cf015aeb7a`

---

## Key Changes & Verified Hardware Features
1. **Upstream Linux `6.18.67` LTS + ACK Base (`7437c512e`):**
   - Merged `linux-6.18.y` (`v6.18.67`) onto AOSP `android17-6.18-lts` preserving the ACK `io_uring_cmd_tw_t` ABI and all SM6225/Khaje `tapas`/`topaz` board & driver adaptations.
   - Integrated **BakaSU** (`v4.2.0-rc3-8b98ae91`, `u:r:ksu:s0`) and **Baseband-Guard** LSM (`BBG_ENABLED`, `CONFIG_LSM` includes `baseband_guard`).
   - Added GENI console port suspend/resume guards, `zram` `max_comp_streams` sysfs shim for `libfs_mgr`, disabled writable interconnect debugfs, and ported universal defaults (`down_rate_limit_us = 10000`, `vm_swappiness = 100`, `page_cluster = 0`).
2. **Proprietary & SM6225 Platform Drivers + `s2idle` / LTO Fixes (`6f11ceab4`, `765555889`):**
   - Preserved `stm_nfc_i2c.ko`, `ashmem.ko`, `goodix_fp.ko`, `fpc1020_platform_tee.ko`, `rtc-pm8xxx.ko`, `leds-qpnp-vibrator-ldo-tz.ko`, and `adsprpc-515`.
   - Ported `qcom_wdt_core.c` (`s2idle` watchdog disable), `qcom-ngd-ctrl.c` 5s QMI wait timeout, `dwc3-msm-core.c` IRQ guard, `arm-smmu.c` parent-walking cells helper, `dma-mapping-fast` / `io-pgtable-fast` bounds fixes, `smp2p`, `minidump_memory`, and `sha384_software.c` stack-frame reduction for Full Clang LTO.
3. **All 13 Techpacks + Gate 2 Pointer/CFI Cleanliness (`851197b12`):**
   - Ported `qcacld-3.0` (`ce_main.c` `-EIO` recovery, `dbglog_host.c` rate-limited `-EMSGSIZE`), FT3418 DT2W `/proc/tp_gesture` + `panel_event_notifier`, display 60/90/120 Hz sync (`mi_disp_k618`), `bengal.c` FORTIFY LTO `memcpy`, RCU-safe `dma_fence_ops` (`kgsl` + `sde`), and updated `.remove`/`.probe` callbacks across `touch-drivers`, `securemsm-kernel`, `mmrm-driver`, `camera-kernel`, and `audio-kernel` (0 `brk #0x55`, 0 incompatible-function-pointer warnings).
4. **Universal AK3 & Recovery Touch (`dd3536c01`):**
   - Stock-style GKI naming (`-android17-8-g<12hex>`, keeping `root@sanketrohilla`).
   - `stage1_modules.load.recovery` loads `xiaomi_touch.ko`, `focaltech_fts_i2c.ko`, `goodix_ts.ko`, `nt36xxx-i2c.ko`, and `synaptics_tcm_ts.ko`.
   - Step A (`boot_a`), Step B (`vendor_boot_a`), Step C (`vendor_dlkm_a` via super extents + SHA-256 readback `59f42a22114fb91db4e7ac084e522548b11710e7ce74b651d0294680f5385d19`).
5. **Verified on `2b0b8b93` (crDroid, slot `_a`):**
   - `Enforcing` SELinux, BakaSU (`u:r:ksu:s0`), `314` modules loaded, zero `BUG:`/`Call Trace`/`QDF_BUG`/`WARNING:`.
   - Touch (`fts_ts`), DT2W (`/proc/tp_gesture=1`), Raise to Wake (`pickup Wakeup`), Wi-Fi (`"TP-Link_01D2"`, `-57`/`-54` dBm), Audio (`bengal-idp-snd-card`), Display (`1080 x 2400` @ `120.00001 Hz`), Sensors (`bmi3x0`, `tmd2755`), Camera (`7` devices) + Torch + Fingerprint (`HAL deaths: 0`), and `s2idle` deep sleep (`mem_sleep=[s2idle]`, `suspend_stats/success = 13`, `failed_suspend_late=0`, `failed_suspend_noirq=0`, `failed_resume=0`).

---

## Flash Instructions
1. Reboot into OrangeFox / TWRP recovery.
2. Flash `AnyKernel3-6.18.67-tapas-topaz-BakaSU-FullLTO.zip` (or `-NoKSU-FullLTO.zip` for unrooted/Magisk) via Recovery GUI or `adb sideload` (`u:r:recovery:s0`).
3. Confirm AK3 prints `Step A`, `Step B`, and `Step C` with matching `readback sha256`.
4. Reboot to system.
