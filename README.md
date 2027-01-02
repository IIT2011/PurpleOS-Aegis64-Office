# PurpleOS-Aegis64 Office (`Libreoffice/`)

Office productivity suite repository for **PurpleOS / Aegis64**, hosting the native PurpleOS port of **LibreOffice 27.8.0** under `Libreoffice/`.

## PurpleOS Port Highlights
- **VCL Backend (`Libreoffice/vcl/purpleos/`):** Headless Cairo/SVP-based `PurpleOSSalInstance` & `PurpleOSSalSystem` wired to PurpleOS's Ring-3 compositor ABI (`0x1100+`), with 16-byte `[u32; 4]` event polling (`EVENT_POINTER`, `EVENT_KEY`, `EVENT_FOCUS`, `EVENT_CLOSE`, `EVENT_RESIZE`), 60 Hz idle `DoYield` polling, visible-frame selection, and pixel-hash frame deduplication.
- **Toolchain & Platform (`Libreoffice/solenv/gbuild/platform/PURPLEOS_X86_64_GCC.mk`):** Targets `x86_64-purpleos-musl` using the Bootlin GCC 15.1.0 musl cross-toolchain and `lld`.
- **W^X & Startup Fixes:**
  - `bridges/source/cpp_uno/shared/vtablefactory.cxx`: W^X-compliant `PROT_READ | PROT_WRITE` -> `PROT_READ | PROT_EXEC` thunk allocation under `#ifdef PURPLEOS`.
  - `desktop/source/app/check_ext_deps.cxx`: Guards extension-sync restart requests under `PURPLEOS` and handles extension repository sync exceptions cleanly.

## Building `soffice.bin`
```bash
cd Libreoffice
PATH=/home/antigravity/toolchain/x86-64--musl--bleeding-edge-2025.08-1/bin:$PATH \
PURPLEOS_SYSROOT=/home/antigravity/toolchain/x86-64--musl--bleeding-edge-2025.08-1/x86_64-buildroot-linux-musl/sysroot \
make -j4 Executable_soffice_bin
```

## Current Status (2027-01-02)
- Verified in PurpleOS QEMU: **LibreOffice Start Center** and **LibreOffice Writer** launch, render inside the PurpleOS compositor window (`1024x628`), and respond to mouse and keyboard input.
- Known remaining issues: toolbar/sidebar icons (`libpng` short-read/CRC error on `/lo`) and Fontconfig bundled font configuration (`fc_local.conf`).

