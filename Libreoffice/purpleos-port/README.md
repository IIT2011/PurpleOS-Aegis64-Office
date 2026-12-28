# LibreOffice Full Port for Purple OS / Aegis64

Self-contained port overlay on top of official `LibreOffice/core` (`24b34dde1`).
Only **7** minimal upstream files are touched (`53 insertions(+), 4 deletions(-)` in `purpleos-port/upstream.patch`), so future LibreOffice releases rebase cleanly:

- `configure.ac` — `purpleos*)` host target (`COM=GCC`, `GUIBASE=headless`, `OS=PURPLEOS`, `PLATFORMID=purpleos_x86_64`, no CUPS/D-Bus/online-update).
- `vcl/Module_vcl.mk` — builds `Library_vclplug_purpleos` when `OS=PURPLEOS`.
- `vcl/headless/svpinst.cxx` — guards `pthread_atfork` under `#ifndef PURPLEOS`.
- `vcl/unx/generic/font/fontconfig.cxx` — registers Purple OS & bundled font directories via `FcConfigAppFontAddDir`.
- `desktop/source/app/officeipcthread.cxx` — disables Unix socket / D-Bus single-instance IPC under `PURPLEOS`.
- `desktop/source/app/lockfile2.cxx` — skips the profile lockfile warning dialog under `PURPLEOS`.
- `desktop/source/app/userinstall.cxx` — skips POSIX `chmod` / `copyRecursive` presets bootstrap under `PURPLEOS` (`APDATA01` handles profile state).

## Added Modules
- `solenv/gbuild/platform/PURPLEOS_X86_64_GCC.mk` — static `x86_64-purpleos` gbuild target (`-DPURPLEOS -DDISABLE_DYNLOADING -DHAVE_UNIX_DLAPI=0`, full C++20 exceptions/RTTI).
- `vcl/purpleos/` (`Library_vclplug_purpleos.mk`):
  - `purpleos_bridge.{h,cxx}` — verified Aegis64 ring-3 syscall bridge (`0x1100`–`0x1118`).
  - `purpleos_compositor.{hxx,cxx}` — stride-safe `ARGB32` frame packing, damage tracking, live resize sync.
  - `purpleos_appbar.{hxx,cxx}` — dynamic native Purple OS Application Bar bridge carrying LibreOffice's official `SalMenu` hierarchy (`uiconfig/*/menubar/menubar.xml`).
  - `purpleos_menu.{hxx,cxx}` — mirrors LibreOffice `SalMenu` trees into `AppBarBridge`, stripping `~` mnemonics (preserving literal `~~`) and omitting separators.
  - `purpleos_input.{hxx,cxx}` — keyboard (modifiers, ASCII, navigation, `F1–F12`), mouse button, and wheel event translator.
  - `purpleos_clipboard.cxx` — UTF-8 clipboard (`SYS_CLIPBOARD_PUSH` / `SYS_CLIPBOARD_GET`).
  - `purpleos_profile.{hxx,cxx}` — `APDATA01` user-profile path normalizer (traversal & dot-segment rejection, duplicate-slash collapse, 128-byte key cap) with weak `purpleos_apdata_{set,get,del}` runtime hooks.
  - `purpleos_fonts.{hxx,cxx}` — Purple OS font directory scanner (`/System/Fonts`, `/System/Core/Fonts`, `share/fonts/truetype`, `share/fonts/opentype`) filtering `.ttf`, `.otf`, `.ttc`, `.woff2` while rejecting bare dotfiles.
  - `purpleos_inst.cxx` — `PurpleOSSalInstance` & `PurpleOSSalSystem`.
- `avmedia/source/purpleos/purpleos_audio.{hxx,cxx}` — PCM audio sink hook (`purpleos_audio_submit_pcm_s16`).
- `sal/osl/purpleos/purpleos_sal_shims.cxx` — monotonic ticks, console logging, single-process `fork` guard.
- `purpleos-port/configure.purpleos.sh` — strips X11/GTK/Qt/D-Bus/GIO/dconf/CUPS/Avahi/BlueZ/GStreamer/Skia/OpenCL/OpenGL/JVM/Breakpad/online-update while keeping the full Office suite (`sw`, `sc`, `sd`, `starmath`, `dbaccess`, `chart2`, PDF, Basic/Python/JS scripting, all 20 icon themes (`breeze`, `colibre`, `elementary`, `karasa_jaga`, `sifr`, `sukapura` + dark & SVG variants) + all 25 bundled `more_fonts` packs via `--with-fonts`).
- `purpleos-port/app.toml` — ZYRIX package manifest for `org.libreoffice.apapplication`.

## Verified on Host
- `g++ -std=c++20 -Wall -Wextra -Werror` compilation and smoke tests passed for:
  - `purpleos_appbar`, `purpleos_input`, `purpleos_menu` (11 official Writer menus serialized cleanly to JSON).
  - `purpleos_profile` (normalization, duplicate-slash collapse, `..`/NUL/control-char/length rejection, weak vault round-trip).
  - `purpleos_fonts` (extension filtering, dotfile rejection, recursive directory scan).
- `bash -n purpleos-port/configure.purpleos.sh` passed.

## Building on a Linux Host / CI Runner
Requires `clang`/`lld` (or `gcc`/`g++`), `autoconf`, `automake`, `bison`, `flex`, `gperf`, `cmake`, `meson`, `ninja`, `pkg-config`, `python3`, >= 20 GB free disk, and an `x86_64-purpleos` `musl` + `libc++` sysroot:

```bash
export PURPLEOS_SDK_ROOT=/path/to/PurpleOS-Aegis_64
export PURPLEOS_SYSROOT=/path/to/x86_64-purpleos-sysroot
./purpleos-port/configure.purpleos.sh
make -j"$(nproc)"
```
