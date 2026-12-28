#!/usr/bin/env bash
# Full-suite LibreOffice configure script for Purple OS / Aegis64 (x86_64).
# Strips all Linux-only daemons/toolkits (X11, GTK, Qt, D-Bus, GIO, dconf,
# RandR, CUPS, Avahi, BlueZ, GStreamer, OpenCL/OpenGL, Skia, JVM/BeanShell,
# Breakpad, online-update) while keeping the FULL Office suite:
# Writer, Calc, Impress, Draw, Math, Base (SQLite), Chart, Basic/Python/JS
# scripting, PDF import/export, WebDAV/TLS, fonts, and themes.
set -euo pipefail

: "${PURPLEOS_SDK_ROOT:?Set PURPLEOS_SDK_ROOT to a PurpleOS-Aegis_64 checkout}"
: "${PURPLEOS_SYSROOT:?Set PURPLEOS_SYSROOT to the x86_64-purpleos musl + libc++ sysroot}"

./autogen.sh \
  --host=x86_64-unknown-purpleos \
  --enable-headless \
  --disable-dynamic-loading \
  --disable-debug \
  --disable-symbols \
  \
  --disable-gtk3 \
  --disable-qt5 \
  --disable-qt6 \
  --disable-randr \
  --disable-skia \
  --disable-opengl \
  --disable-opencl \
  \
  --disable-dbus \
  --disable-gio \
  --disable-dconf \
  --disable-cups \
  --disable-avahi \
  --disable-sdremote \
  --disable-sdremote-bluetooth \
  \
  --disable-gstreamer-1-0 \
  --disable-qt6-multimedia \
  \
  --disable-postgresql-sdbc \
  --disable-ldap \
  --disable-scripting-beanshell \
  --without-java \
  \
  --disable-online-update \
  --disable-breakpad \
  \
  --with-theme="breeze breeze_dark breeze_dark_svg breeze_svg colibre colibre_svg colibre_dark colibre_dark_svg elementary elementary_svg karasa_jaga karasa_jaga_svg sifr sifr_svg sifr_dark sifr_dark_svg sukapura sukapura_dark sukapura_dark_svg sukapura_svg" \
  --with-fonts \
  \
  CFLAGS="--sysroot=${PURPLEOS_SYSROOT} -O2 -DPURPLEOS -DDISABLE_DYNLOADING -DHAVE_UNIX_DLAPI=0" \
  CXXFLAGS="--sysroot=${PURPLEOS_SYSROOT} -O2 -DPURPLEOS -DDISABLE_DYNLOADING -DHAVE_UNIX_DLAPI=0" \
  LDFLAGS="--sysroot=${PURPLEOS_SYSROOT} -fuse-ld=lld -static" \
  "$@"
